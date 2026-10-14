/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_div_aw.c

@brief
    Calculate division of numerator by denominator using method of
    multiply numerator with inverted denominator
    in fixed-point arithmetic using HVX instructions.

    Function for inversion is approximated in specified input range from 0.5 to 1.0,
    where inputs and outputs are in Q31 and Q16 format, respectively.

    Approximation is performed using the following method:

    1) Input range is split into 16 equidistant segments
    2) For each segment, Numpy's polynomial package is used to find the best
       polynomial approximation of order N with the corresponding C0, C1, ..., Cn.
    3) VLUT instructions are used to select appropriate coefficients for each input sample
    4) Horner's method is used to compute polynomial values:
       f(x) = ((((Cn*x + Cn-1)*x + Cn-2)*x + ...)*x + C1)*x + C0

=============================================================================**/

#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/256)  /* vector chunks */
#define L2FETCH_AHEAD    (BLOCK_SIZE)

/* Polynomial coefficients */
static const int32_t c0_coeffs[16] __attribute__((aligned(VLEN))) =
{
1302112642,1227559734,1161392118,1101209295,1046895799, 998422486, 954073989, 913197885,
 875723167, 841262689, 809347543, 779945608, 752571468, 726991444, 703374290, 681571157,
};
static const int32_t c1_coeffs[16] __attribute__((aligned(VLEN))) =
{
-1263098469,-1122615343,-1004867673,-903424741,-816517199,-742659064,-678152703,-621290306,
-571348929,-527268692,-488023773,-453211402,-421957655,-393761255,-368594791,-346098326,
};
static const int32_t c2_coeffs[16] __attribute__((aligned(VLEN))) =
{
1225112156,1026537705, 869360472, 741098994, 636788963, 552376615, 481999080, 422667570,
 372746542, 330453958, 294257583, 263341568, 236577398, 213265660, 193151460, 175741679,
};
static const int32_t c3_coeffs[16] __attribute__((aligned(VLEN))) =
{
-1188131478,-938586827,-752059050,-607886669,-496585515,-410820180,-342561233,-287526557,
-243166348,-207094500,-177416957,-153010102,-132635845,-115502973,-101212212, -89235372,
};
static const int32_t c4_coeffs[16] __attribute__((aligned(VLEN))) =
{
1843415232,1372933876,1040842526, 797721261, 619556464, 488831217, 389514384, 312933231,
 253799615, 207646587, 171144662, 142240372, 118973936, 100085157,  84854317,  72494705,
};

/**
 * @brief       Function calculates division of two vectors.
 * @param[in]   input_1   Input array of 32-bit elements in Q31 format.
 * @param[in]   input_2   Input array of 32-bit elements in Q31 format.
 * @param[out]  output  Output array of 32-bit elements in Q16 format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */
int32_t qhmath_hvx_div_aw(int32_t *restrict input_1,
                          int32_t *restrict input_2,
                          int32_t *restrict output,
                          uint32_t size)
{
    HVX_Vector *input_1_ptr, *input_2_ptr;
    HVX_UVector *output_v_ptr;
    HVX_Vector input_min_v;
    HVX_Vector shift_in_h_v;
    HVX_Vector input_shifted_v;
    HVX_Vector vlut_indexes_v;
    HVX_Vector y_tmp_even_v;
    HVX_Vector y_tmp_odd_v;
    HVX_Vector sline1p, sline1c, sline1, sline2;
    HVX_Vector sline3, sline3p, sline3c, sline4;
    HVX_Vector sout;
    HVX_Vector const_1, const_neg;
    HVX_Vector sign_change_1, sign_change_2;
    HVX_Vector n_abs_1, n_abs_2, d_abs_1, d_abs_2;
    HVX_Vector d_norm_cnt_1, d_norm_cnt_2;
    HVX_Vector mul_res_32_1, mul_res_32_2;
    HVX_Vector shift_cnt_const, shift_cnt_1, shift_cnt_2;
    HVX_Vector neg_res_1, neg_res_2;
    HVX_VectorPair c0_coeff_l_vp, c0_coeff_h_vp, c0_coeff_d_vp;
    HVX_VectorPair c0_even_odd_vp;
    HVX_VectorPair c1_coeff_l_vp, c1_coeff_h_vp, c1_coeff_d_vp;
    HVX_VectorPair c1_even_odd_vp;
    HVX_VectorPair c2_coeff_l_vp, c2_coeff_h_vp, c2_coeff_d_vp;
    HVX_VectorPair c2_even_odd_vp;
    HVX_VectorPair c3_coeff_l_vp, c3_coeff_h_vp, c3_coeff_d_vp;
    HVX_VectorPair c3_even_odd_vp;
    HVX_VectorPair c4_coeff_l_vp, c4_coeff_h_vp, c4_coeff_d_vp;
    HVX_VectorPair c4_even_odd_vp;
    HVX_VectorPred sign_res_1, sign_res_2;
    HVX_DV y_even_odd_dv;

    int32_t block;
    int32_t l2fetch_block;
    int32_t leftover = size & 63;
    int32_t vectors_in_rounddown = size / 64;
    int32_t leftover_size = leftover * sizeof(int32_t);

    /* Check input arguments. Return error status if some argument has invalid value */
    if (((input_1 == 0) || input_2 == 0) || (output == 0) || (size == 0))
    {
        return -1;
    }

    input_1_ptr = (HVX_Vector *) input_1;
    input_2_ptr = (HVX_Vector *) input_2;
    output_v_ptr = (HVX_UVector *) output;

    /*
     * If input1 data is not aligned to HVX vector size, compose aligned vectors
     * from data loaded in sline1p and sline1c
     */
    sline1p = *input_2_ptr++;
    sline3p = *input_1_ptr++;

    /* Split 32-bit coefficients to lower and upper part in order to obtain them later with VLUT16. */
    c0_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)(c0_coeffs)));
    c1_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)(c1_coeffs)));
    c2_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)(c2_coeffs)));
    c3_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)(c3_coeffs)));
    c4_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)(c4_coeffs)));

    /* Prepare vector of INPUT_MIN values, that is used later in shifting input range. */
    input_min_v = Q6_Vh_vsplat_R(16384);
    const_1 = Q6_V_vsplat_R(1);
    const_neg = Q6_V_vsplat_R(0x7FFFFFFF);

    /*
     * Handle number of whole vectors in input data.
     * Don't process last vector in order to avoid out-of-boundary load.
     */
    for (int32_t i = vectors_in_rounddown - 1; i > 0; i -= BLOCK_SIZE)
    {
        block = Q6_R_min_RR(i, BLOCK_SIZE);
        l2fetch_block = Q6_R_min_RR(i - L2FETCH_AHEAD, BLOCK_SIZE);

        if (l2fetch_block > 0)
        {
            l2fetch(input_1_ptr + L2FETCH_AHEAD, 256, 255, l2fetch_block, 0);
            l2fetch(input_2_ptr + L2FETCH_AHEAD, 256, 255, l2fetch_block, 0);
        }

        /* Process two vectors at a time */
        for (int32_t j = 0; j < block; ++j)
        {
            sline1c = *input_2_ptr++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t)input_2);
            sline1p = sline1c;
            sline1c = *input_2_ptr++;
            sline2 = Q6_V_valign_VVR(sline1c, sline1p, (size_t)input_2);
            sline1p = sline1c;

            sline3c = *input_1_ptr++;
            sline3 = Q6_V_valign_VVR(sline3c, sline3p, (size_t)input_1);
            sline3p = sline3c;
            sline3c = *input_1_ptr++;
            sline4 = Q6_V_valign_VVR(sline3c, sline3p, (size_t)input_1);
            sline3p = sline3c;

            /* Handle result sign */
            sign_change_1 = Q6_V_vxor_VV(sline1, sline3);
            sign_change_2 = Q6_V_vxor_VV(sline2, sline4);
            sign_res_1 = Q6_Q_vcmp_gt_VuwVuw(sign_change_1, const_neg);
            sign_res_2 = Q6_Q_vcmp_gt_VuwVuw(sign_change_2, const_neg);

            /* Use absolute values in calculations */
            n_abs_1 = Q6_Vw_vabs_Vw_sat(sline3);
            n_abs_2 = Q6_Vw_vabs_Vw_sat(sline4);
            d_abs_1 = Q6_Vw_vabs_Vw_sat(sline1);
            d_abs_2 = Q6_Vw_vabs_Vw_sat(sline2);

            /* Normalize: put denominator in range between 0.5 and 1.0 in signed type */
            d_norm_cnt_1 = Q6_Vuw_vcl0_Vuw(d_abs_1);
            d_norm_cnt_1 = Q6_Vw_vsub_VwVw(d_norm_cnt_1, const_1);
            d_norm_cnt_2 = Q6_Vuw_vcl0_Vuw(d_abs_2);
            d_norm_cnt_2 = Q6_Vw_vsub_VwVw(d_norm_cnt_2, const_1);

            sline1 = Q6_Vw_vasl_VwVw(d_abs_1, d_norm_cnt_1);
            sline2 = Q6_Vw_vasl_VwVw(d_abs_2, d_norm_cnt_2);

            /* Take upper half-words from input vectors */
            shift_in_h_v = Q6_Vh_vshuffo_VhVh(sline2, sline1);

            /*
             * Shift input range from [INPUT_MIN, INPUT_MAX] to [0, INPUT_MAX - INPUT_MIN],
             * where INPUT_MIN and INPUT_MAX represent minimum and maximum of input range
             * in fixed-point and they are calculated as:
             * INPUT_MIN = input_min * 2^Q,
             * INPUT_MAX = input_max * 2^Q
             * Q is number from 0 to 31, depending on input format (i.e number 30 for Q1.30).
             * input_min and input_max are minimum and maximum of input range in float-point.
             */
            input_shifted_v = Q6_Vh_vsub_VhVh(shift_in_h_v, input_min_v);
            vlut_indexes_v = Q6_Vh_vmpy_VhRh_s1_rnd_sat(input_shifted_v, 0x1ffd1ffd);

            /* From lookup table obtain the lower and upper half word of 32-bit polynomial coefficients */
            c0_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c0_coeff_d_vp), 0);
            c0_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c0_coeff_d_vp), 0);

            c1_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c1_coeff_d_vp), 0);
            c1_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c1_coeff_d_vp), 0);

            c2_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c2_coeff_d_vp), 0);
            c2_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c2_coeff_d_vp), 0);

            c3_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c3_coeff_d_vp), 0);
            c3_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c3_coeff_d_vp), 0);

            c4_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c4_coeff_d_vp), 0);
            c4_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c4_coeff_d_vp), 0);

            /* Compose vector of 32-bit coefficients from obtained vectors of lower and upper half words */
            c0_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp), 2);

            c1_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp), 2);

            c2_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp), 2);

            c3_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp), 2);

            c4_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp), 2);

            /* Calculate polynomial values */
            y_even_odd_dv.V.lo = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(c4_even_odd_vp), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.lo, Q6_V_lo_W(c4_even_odd_vp), sline1);
            y_even_odd_dv.V.hi = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(c4_even_odd_vp), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.hi, Q6_V_hi_W(c4_even_odd_vp), sline2);
            y_even_odd_dv.V.lo = Q6_Vw_vasr_VwR(y_even_odd_dv.V.lo,2);
            y_even_odd_dv.V.hi = Q6_Vw_vasr_VwR(y_even_odd_dv.V.hi,2);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c3_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c2_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,1);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,1);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c1_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,2);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,2);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c0_even_odd_vp);

            /* Result is n * 1/d */
            mul_res_32_1 = Q6_Vw_vmpy_VwVw_s1_rnd_sat(n_abs_1, y_even_odd_dv.V.lo);
            mul_res_32_2 = Q6_Vw_vmpy_VwVw_s1_rnd_sat(n_abs_2, y_even_odd_dv.V.hi);

            shift_cnt_const = Q6_V_vsplat_R(27 - 16);
            shift_cnt_1 = Q6_Vw_vsub_VwVw(shift_cnt_const, d_norm_cnt_1);

            shift_cnt_2 = Q6_Vw_vsub_VwVw(shift_cnt_const, d_norm_cnt_2);

            mul_res_32_1 = Q6_Vw_vlsr_VwVw(mul_res_32_1, shift_cnt_1);
            mul_res_32_2 = Q6_Vw_vlsr_VwVw(mul_res_32_2, shift_cnt_2);

            neg_res_1 = Q6_V_vnot_V(mul_res_32_1);
            neg_res_1 = Q6_Vw_vadd_VwVw_sat(neg_res_1, const_1);

            neg_res_2 = Q6_V_vnot_V(mul_res_32_2);
            neg_res_2 = Q6_Vw_vadd_VwVw_sat(neg_res_2, const_1);

            /* Chose positive or negative result */
            mul_res_32_1 = Q6_V_vmux_QVV(sign_res_1, neg_res_1, mul_res_32_1);
            mul_res_32_2 = Q6_V_vmux_QVV(sign_res_2, neg_res_2, mul_res_32_2);

            /* Unaligned store and increment the pointers of output vectors */
            *output_v_ptr++ = mul_res_32_1;
            *output_v_ptr++ = mul_res_32_2;
        }
    }

    /* Handle last whole vector from input data */
    if (vectors_in_rounddown > 0)
    {
        sline1c = *input_2_ptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_2);
        sline1p = sline1c;

        sline1c = is_aligned(input_2_ptr, VLEN) && leftover == 0 ? sline1p : *input_2_ptr++;
        sline2 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_2);
        sline1p = sline1c;

        sline3c = *input_1_ptr++;
        sline3 = Q6_V_valign_VVR(sline3c, sline3p, (size_t) input_1);
        sline3p = sline3c;

        sline3c = is_aligned(input_1_ptr, VLEN) && leftover == 0 ? sline3p : *input_1_ptr++;
        sline4 = Q6_V_valign_VVR(sline3c, sline3p, (size_t) input_1);
        sline3p = sline3c;

        /* Handle result sign */
        sign_change_1 = Q6_V_vxor_VV(sline1, sline3);
        sign_change_2 = Q6_V_vxor_VV(sline2, sline4);
        sign_res_1 = Q6_Q_vcmp_gt_VuwVuw(sign_change_1, const_neg);
        sign_res_2 = Q6_Q_vcmp_gt_VuwVuw(sign_change_2, const_neg);

        /* Use absolute values in calculations */
        n_abs_1 = Q6_Vw_vabs_Vw_sat(sline3);
        n_abs_2 = Q6_Vw_vabs_Vw_sat(sline4);
        d_abs_1 = Q6_Vw_vabs_Vw_sat(sline1);
        d_abs_2 = Q6_Vw_vabs_Vw_sat(sline2);

        /* Normalize: put denominator in range between 0.5 and 1.0 in signed type */
        d_norm_cnt_1 = Q6_Vuw_vcl0_Vuw(d_abs_1);
        d_norm_cnt_1 = Q6_Vw_vsub_VwVw(d_norm_cnt_1, const_1);
        d_norm_cnt_2 = Q6_Vuw_vcl0_Vuw(d_abs_2);
        d_norm_cnt_2 = Q6_Vw_vsub_VwVw(d_norm_cnt_2, const_1);

        sline1 = Q6_Vw_vasl_VwVw(d_abs_1, d_norm_cnt_1);
        sline2 = Q6_Vw_vasl_VwVw(d_abs_2, d_norm_cnt_2);

        /* Take upper half-words from input vectors */
        shift_in_h_v = Q6_Vh_vshuffo_VhVh(sline2, sline1);

        /*
         * Shift input range from [INPUT_MIN, INPUT_MAX] to [0, INPUT_MAX - INPUT_MIN],
         * where INPUT_MIN and INPUT_MAX represent minimum and maximum of input range
         * in fixed-point and they are calculated as:
         * INPUT_MIN = input_min * 2^Q,
         * INPUT_MAX = input_max * 2^Q
         * Q is number from 0 to 31, depending on input format (i.e number 30 for Q1.30).
         * input_min and input_max are minimum and maximum of input range in float-point.
         */
        input_shifted_v = Q6_Vh_vsub_VhVh(shift_in_h_v, input_min_v);

        vlut_indexes_v = Q6_Vh_vmpy_VhRh_s1_rnd_sat(input_shifted_v, 0x1ffd1ffd);

        /* From lookup table obtain the lower and upper half word of 32-bit polynomial coefficients */
        c0_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c0_coeff_d_vp), 0);
        c0_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c0_coeff_d_vp), 0);

        c1_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c1_coeff_d_vp), 0);
        c1_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c1_coeff_d_vp), 0);

        c2_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c2_coeff_d_vp), 0);
        c2_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c2_coeff_d_vp), 0);

        c3_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c3_coeff_d_vp), 0);
        c3_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c3_coeff_d_vp), 0);

        c4_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c4_coeff_d_vp), 0);
        c4_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c4_coeff_d_vp), 0);

        /* Compose vector of 32-bit coefficients from obtained vectors of lower and upper half words */
        c0_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp), 2);

        c1_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp), 2);

        c2_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp), 2);

        c3_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp), 2);

        c4_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp), 2);

        /* Calculate polynomial values */
        y_even_odd_dv.V.lo = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(c4_even_odd_vp), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.lo, Q6_V_lo_W(c4_even_odd_vp), sline1);
        y_even_odd_dv.V.hi = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(c4_even_odd_vp), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.hi, Q6_V_hi_W(c4_even_odd_vp), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasr_VwR(y_even_odd_dv.V.lo,2);
        y_even_odd_dv.V.hi = Q6_Vw_vasr_VwR(y_even_odd_dv.V.hi,2);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c3_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c2_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,1);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,1);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c1_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,2);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,2);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c0_even_odd_vp);

        /* Result is n * 1/d */
        mul_res_32_1 = Q6_Vw_vmpy_VwVw_s1_rnd_sat(n_abs_1, y_even_odd_dv.V.lo);
        mul_res_32_2 = Q6_Vw_vmpy_VwVw_s1_rnd_sat(n_abs_2, y_even_odd_dv.V.hi);

        shift_cnt_const = Q6_V_vsplat_R(27 - 16);
        shift_cnt_1 = Q6_Vw_vsub_VwVw(shift_cnt_const, d_norm_cnt_1);

        shift_cnt_2 = Q6_Vw_vsub_VwVw(shift_cnt_const, d_norm_cnt_2);

        mul_res_32_1 = Q6_Vw_vlsr_VwVw(mul_res_32_1, shift_cnt_1);
        mul_res_32_2 = Q6_Vw_vlsr_VwVw(mul_res_32_2, shift_cnt_2);

        neg_res_1 = Q6_V_vnot_V(mul_res_32_1);
        neg_res_1 = Q6_Vw_vadd_VwVw_sat(neg_res_1, const_1);

        neg_res_2 = Q6_V_vnot_V(mul_res_32_2);
        neg_res_2 = Q6_Vw_vadd_VwVw_sat(neg_res_2, const_1);

        /* Chose positive or negative result */
        mul_res_32_1 = Q6_V_vmux_QVV(sign_res_1, neg_res_1, mul_res_32_1);
        mul_res_32_2 = Q6_V_vmux_QVV(sign_res_2, neg_res_2, mul_res_32_2);

        /* Unaligned store and increment the pointers of output vectors */
        *output_v_ptr++ = mul_res_32_1;
        *output_v_ptr++ = mul_res_32_2;
    }

    /* Handle leftover elements. */
    if (leftover > 0)
    {
        if (leftover > 32)
        {
            /* Load 2 vectors */
            sline1c = *input_2_ptr++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_2);
            sline1p = sline1c;

            sline1c = (is_in_one_chunk(input_2_ptr, leftover_size-32*sizeof(int32_t), VLEN)
                       ? sline1p
                       : *input_2_ptr++);

            sline2 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_2);

            sline3c = *input_1_ptr++;
            sline3 = Q6_V_valign_VVR(sline3c, sline3p, (size_t) input_1);
            sline3p = sline3c;

            sline3c = (is_in_one_chunk(input_1_ptr, leftover_size-32*sizeof(int32_t), VLEN)
                       ? sline3p
                       : *input_1_ptr++);

            sline4 = Q6_V_valign_VVR(sline3c, sline3p, (size_t) input_1);
        }
        else
        {
            /* Load only one vector */
            sline1c = (is_in_one_chunk(input_2_ptr, leftover_size, VLEN)
                       ? sline1p
                       : *input_2_ptr++);

            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_2);

            sline2 = sline1;

            sline3c = (is_in_one_chunk(input_1_ptr, leftover_size, VLEN)
                       ? sline3p
                       : *input_1_ptr++);

            sline3 = Q6_V_valign_VVR(sline3c, sline3p, (size_t) input_1);

            sline4 = sline3;
        }

        /* Handle result sign */
        sign_change_1 = Q6_V_vxor_VV(sline1, sline3);
        sign_change_2 = Q6_V_vxor_VV(sline2, sline4);
        sign_res_1 = Q6_Q_vcmp_gt_VuwVuw(sign_change_1, const_neg);
        sign_res_2 = Q6_Q_vcmp_gt_VuwVuw(sign_change_2, const_neg);

        /* Use absolute values in calculations */
        n_abs_1 = Q6_Vw_vabs_Vw_sat(sline3);
        n_abs_2 = Q6_Vw_vabs_Vw_sat(sline4);
        d_abs_1 = Q6_Vw_vabs_Vw_sat(sline1);
        d_abs_2 = Q6_Vw_vabs_Vw_sat(sline2);

        /* Normalize: put denominator in range between 0.5 and 1.0 in signed type */
        d_norm_cnt_1 = Q6_Vuw_vcl0_Vuw(d_abs_1);
        d_norm_cnt_1 = Q6_Vw_vsub_VwVw(d_norm_cnt_1, const_1);
        d_norm_cnt_2 = Q6_Vuw_vcl0_Vuw(d_abs_2);
        d_norm_cnt_2 = Q6_Vw_vsub_VwVw(d_norm_cnt_2, const_1);

        sline1 = Q6_Vw_vasl_VwVw(d_abs_1, d_norm_cnt_1);
        sline2 = Q6_Vw_vasl_VwVw(d_abs_2, d_norm_cnt_2);

        /* Take upper half-words from input vectors */
        shift_in_h_v = Q6_Vh_vshuffo_VhVh(sline2, sline1);

        /* Shift input range from [INPUT_MIN, INPUT_MAX] to [0, INPUT_MAX - INPUT_MIN] */
        input_shifted_v = Q6_Vh_vsub_VhVh(shift_in_h_v, input_min_v);

        /* Scale input range from [0, INPUT_MAX - INPUT_MIN] to [0,15] */
        vlut_indexes_v = Q6_Vh_vmpy_VhRh_s1_rnd_sat(input_shifted_v, 0x1ffd1ffd);

        /* From lookup table obtain the lower and upper half word of 32-bit polynomial coefficients */
        c0_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c0_coeff_d_vp), 0);
        c0_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c0_coeff_d_vp), 0);

        c1_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c1_coeff_d_vp), 0);
        c1_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c1_coeff_d_vp), 0);

        c2_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c2_coeff_d_vp), 0);
        c2_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c2_coeff_d_vp), 0);

        c3_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c3_coeff_d_vp), 0);
        c3_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c3_coeff_d_vp), 0);

        c4_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c4_coeff_d_vp), 0);
        c4_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c4_coeff_d_vp), 0);

        /* Compose vector of 32-bit coefficients from obtained vectors of lower and upper half words */
        c0_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp), 2);

        c1_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp), 2);

        c2_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp), 2);

        c3_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp), 2);

        c4_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp), 2);

        /* Calculate polynomial values */
        y_even_odd_dv.V.lo = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(c4_even_odd_vp), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.lo, Q6_V_lo_W(c4_even_odd_vp), sline1);
        y_even_odd_dv.V.hi = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(c4_even_odd_vp), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.hi, Q6_V_hi_W(c4_even_odd_vp), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasr_VwR(y_even_odd_dv.V.lo,2);
        y_even_odd_dv.V.hi = Q6_Vw_vasr_VwR(y_even_odd_dv.V.hi,2);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c3_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c2_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,1);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,1);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c1_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,2);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,2);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c0_even_odd_vp);

        /* Result is n * 1/d */
        mul_res_32_1 = Q6_Vw_vmpy_VwVw_s1_rnd_sat(n_abs_1, y_even_odd_dv.V.lo);
        mul_res_32_2 = Q6_Vw_vmpy_VwVw_s1_rnd_sat(n_abs_2, y_even_odd_dv.V.hi);

        shift_cnt_const = Q6_V_vsplat_R(27 - 16);
        shift_cnt_1 = Q6_Vw_vsub_VwVw(shift_cnt_const, d_norm_cnt_1);
        shift_cnt_2 = Q6_Vw_vsub_VwVw(shift_cnt_const, d_norm_cnt_2);

        mul_res_32_1 = Q6_Vw_vlsr_VwVw(mul_res_32_1, shift_cnt_1);
        mul_res_32_2 = Q6_Vw_vlsr_VwVw(mul_res_32_2, shift_cnt_2);

        neg_res_1 = Q6_V_vnot_V(mul_res_32_1);
        neg_res_1 = Q6_Vw_vadd_VwVw_sat(neg_res_1, const_1);

        neg_res_2 = Q6_V_vnot_V(mul_res_32_2);
        neg_res_2 = Q6_Vw_vadd_VwVw_sat(neg_res_2, const_1);

        /* Chose positive or negative result */
        mul_res_32_1 = Q6_V_vmux_QVV(sign_res_1, neg_res_1, mul_res_32_1);
        mul_res_32_2 = Q6_V_vmux_QVV(sign_res_2, neg_res_2, mul_res_32_2);

        if (leftover > 32)
        {
            *output_v_ptr++ = mul_res_32_1;
            vstu_variable(output_v_ptr, leftover_size - 32 * sizeof(int32_t), mul_res_32_2);
        }
        else
        {
            sout = mul_res_32_1;
            vstu_variable(output_v_ptr, leftover_size, sout);
        }
    }

    return 0;
}
