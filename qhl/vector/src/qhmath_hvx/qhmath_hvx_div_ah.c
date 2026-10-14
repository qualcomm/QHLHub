/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_div_ah.c

@brief
    Calculate division of numerator by denominator using method of
    multiply numerator with inverted denominator
    in fixed-point arithmetic using HVX instructions.

    Function for inversion is approximated in specified input range from 0.5 to 1.0,
    where inputs and outputs are in Q15 and Q14 format, respectively.

    Approximation is performed using the following method:

    1) Input range is split into 16 equidistant segments
    2) For each segment, Numpy's polynomial package is used to find the best
       polynomial approximation of order N with the corresponding C0, C1, ..., Cn.
    3) VLUT instructions are used to select appropriate coefficients for each input sample
    4) Horner's method is used to compute polynomial values:
       f(x) = ((((Cn*x + Cn-1)*x + Cn-2)*x + ...)*x + C1)*x + C0

=============================================================================**/

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include <hexagon_types.h>
#include <stddef.h>

#define BLOCK_SIZE       (8*1024/VLEN)  /* vector chunks */
#define L2FETCH_AHEAD    (BLOCK_SIZE)

/* output format from 1/x is Q14, but function returns Q8 */
#define OUTPUT_QFORMAT      8
#define OUTPUT_QFORMAT_VAL  (14 - OUTPUT_QFORMAT)

/* Polynomial coefficients represented in fixed-point */
static const int32_t c0_coeffs[16] __attribute__((aligned(VLEN))) =
{
  81390557,  76765398,  72635718,  68893752,  65517842,  62482063,  59716717,  57198490,
  54888658,  52732380,  50737284,  48888499,  47156759,  45536895,  44033820,  42625229,
};
static const int32_t c1_coeffs[16] __attribute__((aligned(VLEN))) =
{
-315840972,-280968590,-251553798,-226304662,-204671315,-186145249,-170033765,-155996749,
-143652392,-132587842,-122745416,-113963385,-106032950, -98873727, -92454539, -86634212,
};
static const int32_t c2_coeffs[16] __attribute__((aligned(VLEN))) =
{
 612749905, 514134457, 435553834, 371655797, 319662803, 277261590, 242057011, 212712434,
 187970917, 166678233, 148468425, 132823777, 119203935, 107337726,  97056703,  88037568,
};
static const int32_t c3_coeffs[16] __attribute__((aligned(VLEN))) =
{
-594317321,-470351280,-377036271,-305156110,-249611710,-206475546,-172283388,-145016209,
-122974768,-104761797, -89787045, -77399501, -67002837, -58260992, -50942267, -44730375,
};
static const int32_t c4_coeffs[16] __attribute__((aligned(VLEN))) =
{
 230549335, 172101489, 130540341, 100213671,  77958869,  61500506,  49045863,  39543632,
  32179471,  26336972,  21718709,  18040241,  15063942,  12648742,  10694892,   9090399,
};

/**
 * @brief       Function calculates division of two vectors.
 * @param[in]   input   Input array of 16-bit numerators in the same format as denominators.
 * @param[out]  output  Output array of 16-bit denominators in the same format as numerators.
 * @param[out]  output  Output array of 16-bit results in Q8 format.
 * @param[in]   size  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */
int32_t qhmath_hvx_div_ah(int16_t *restrict input_1, int16_t *restrict input_2, int16_t *restrict output, uint32_t size)
{
    /* Check input arguments. Return error status if some argument has invalid value */
    if ((input_1 == NULL) || (input_2 == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *input1_v_ptr = (HVX_Vector *) input_1;
    HVX_Vector *input2_v_ptr = (HVX_Vector *) input_2;
    HVX_UVector *output_v_ptr = (HVX_UVector *) output;
    HVX_Vector sline1p, sline1c, sline1;
    HVX_Vector sline2p, sline2c, sline2;
    HVX_Vector input_min_v;
    HVX_Vector input_shifted_v;
    HVX_Vector vlut_indexes_v;
    HVX_Vector round_v;
    HVX_Vector x_even_v;
    HVX_Vector y_even_v;
    HVX_Vector y_odd_v;
    HVX_Vector sout;
    int32_t block;
    int32_t l2fetch_block;
    int32_t leftover = size & 63;
    int32_t vectors_in_rounddown = size / 64;
    int32_t leftover_size = leftover * sizeof(int16_t);
    HVX_VectorPair c0_coeff_l_vp, c0_coeff_h_vp, c0_coeff_d_vp;
    HVX_Vector c0_even_v, c0_odd_v;
    HVX_VectorPair c1_coeff_l_vp, c1_coeff_h_vp, c1_coeff_d_vp;
    HVX_Vector c1_even_v, c1_odd_v;
    HVX_VectorPair c2_coeff_l_vp, c2_coeff_h_vp, c2_coeff_d_vp;
    HVX_Vector c2_even_v, c2_odd_v;
    HVX_VectorPair c3_coeff_l_vp, c3_coeff_h_vp, c3_coeff_d_vp;
    HVX_Vector c3_even_v, c3_odd_v;
    HVX_VectorPair c4_coeff_l_vp, c4_coeff_h_vp, c4_coeff_d_vp;
    HVX_Vector c4_even_v, c4_odd_v;
    HVX_Vector n_abs;
    HVX_Vector d_abs;
    HVX_Vector const_zero = Q6_V_vzero();
    HVX_Vector const_1 = Q6_Vh_vsplat_R(1);
    HVX_Vector const_int16max = Q6_Vh_vsplat_R(0x7FFF);
    HVX_Vector sign_change;
    HVX_VectorPred sign_res_q;
    HVX_VectorPred zero_res_q;
    HVX_Vector d_norm_cnt;
    HVX_Vector d_norm;
    HVX_Vector shift_cnt;
    HVX_Vector positive_result_v;
    HVX_Vector negative_result_v;

    /*
     * If input data is not aligned to HVX vector size, compose aligned vectors
     * from data loaded in sline1p and sline2p
     */
    sline1p = *input1_v_ptr++;
    sline2p = *input2_v_ptr++;

    /* Split 32-bit coefficients to lower and upper part in order to obtain them later with VLUT16. */
    c0_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c0_coeffs));
    c1_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c1_coeffs));
    c2_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c2_coeffs));
    c3_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c3_coeffs));
    c4_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c4_coeffs));

    round_v = Q6_V_vsplat_R(0x00000100);

    /* Prepare vector of INPUT_MIN values, that is used later in shifting input range. */
    input_min_v = Q6_Vh_vsplat_R(16384);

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
            l2fetch(input1_v_ptr + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
            l2fetch(input2_v_ptr + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
        }

        /* Process one vector at a time */
        for (int32_t j = 0; j < block; ++j)
        {
            sline1c = *input1_v_ptr++;
            sline2c = *input2_v_ptr++;

            /* Compose vectors of input data from slineNc and slineNp */
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
            sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);

            /* Handle zero denominators - return saturation values */
            zero_res_q = Q6_Q_vcmp_eq_VhVh(sline2, const_zero);

            /* Handle result sign */
            sign_change = Q6_V_vxor_VV(sline1, sline2);
            sign_res_q = Q6_Q_vcmp_gt_VuhVuh(sign_change, const_int16max);

            /* Use absolute values in calculations */
            n_abs = Q6_Vh_vabs_Vh_sat(sline1);
            d_abs = Q6_Vh_vabs_Vh_sat(sline2);

            /* Normalize: put denominator in range between 0.5 and 1.0 in signed type */
            d_norm_cnt = Q6_Vuh_vcl0_Vuh(d_abs);
            d_norm_cnt = Q6_Vh_vsub_VhVh(d_norm_cnt, const_1);
            d_norm = Q6_Vh_vasl_VhVh(d_abs, d_norm_cnt);

            /*
             * Shift input range from [INPUT_MIN, INPUT_MAX] to [0, INPUT_MAX - INPUT_MIN],
             * where INPUT_MIN and INPUT_MAX represent minimum and maximum of input range
             * in fixed-point and they are calculated as:
             * INPUT_MIN = input_min * 2^Q,
             * INPUT_MAX = input_max * 2^Q
             * Q is number from 0 to 15, depending on input format (i.e number 14 for Q1.14).
             * input_min and input_max are minimum and maximum of input range in floating-point.
             */
            input_shifted_v = Q6_Vh_vsub_VhVh(d_norm, input_min_v);

            /*
             * Scale input range from [0, INPUT_MAX - INPUT_MIN] to [0,15] in order
             * to get corresponding coefficient indexes. Prepare the indexes for VLUT
             * by shifting them left by 24. In a such a way byte that carry the index
             * will have zeroes in bits 4 to 7.
             * Both abovementioned steps are done at once by multiplying shifted
             * input vector with pre-calculated scale factor.
             */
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
            c0_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp));
            c0_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp));

            c1_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp));
            c1_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp));

            c2_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp));
            c2_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp));

            c3_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp));
            c3_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp));

            c4_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp));
            c4_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp));

            x_even_v = Q6_Vw_vasl_VwR(d_norm, 16);

            /* Calculate polynomial values corresponding to even and odd elements of input vector */
            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c4_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c4_odd_v, d_norm);

            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c3_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c3_odd_v);

            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, d_norm);

            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c2_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c2_odd_v);

            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, d_norm);

            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c1_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c1_odd_v);

            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, d_norm);

            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c0_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c0_odd_v);

            /* Add rounding factor to each result of polynomial calculation */
            y_even_v = Q6_Vw_vadd_VwVw(y_even_v, round_v);
            y_odd_v = Q6_Vw_vadd_VwVw(y_odd_v, round_v);

            /*
             * Shift right in order to achieve desired output format
             * ie. input_fmt = q15, coeffs_fmt = q23, output_fmt = q14 => shift_fact = 23 - 14 = 9)
             */
            y_even_v = Q6_Vw_vasr_VwR(y_even_v, 9);
            y_odd_v = Q6_Vw_vasr_VwR(y_odd_v, 9);

            /* Apply saturation sat16 */
            sout = Q6_Vh_vsat_VwVw(y_odd_v, y_even_v);

            /* sout is result of 1/d. Output is in Q14 */

            positive_result_v = Q6_Vh_vmpy_VhVh_s1_rnd_sat(n_abs, sout);

            shift_cnt = Q6_Vh_vsplat_R(OUTPUT_QFORMAT_VAL);
            shift_cnt = Q6_Vh_vsub_VhVh(shift_cnt, d_norm_cnt);

            positive_result_v = Q6_Vh_vlsr_VhVh(positive_result_v, shift_cnt);

            /* Prepare negative results */
            negative_result_v = Q6_V_vnot_V(positive_result_v);
            negative_result_v = Q6_Vh_vadd_VhVh_sat(negative_result_v, const_1);

            /* Handle negative results */
            sout = Q6_V_vmux_QVV(sign_res_q, negative_result_v, positive_result_v);

            /* Handle zero denominators - return saturation values */
            sout = Q6_V_vmux_QVV(zero_res_q, const_int16max, sout);

            /* Store output and go to the next whole vector */
            *output_v_ptr++ = sout;

            /* Prepare sline1p and sline2p for next iteration */
            sline1p = sline1c;
            sline2p = sline2c;
        }
    }

    /* Handle last whole vector from input data */
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(input1_v_ptr, VLEN) && leftover == 0 ? sline1p : *input1_v_ptr++;
        sline2c = is_aligned(input2_v_ptr, VLEN) && leftover == 0 ? sline2p : *input2_v_ptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);

        /* Handle zero denominators - return saturation values */
        zero_res_q = Q6_Q_vcmp_eq_VhVh(sline2, const_zero);

        /* Handle result sign */
        sign_change = Q6_V_vxor_VV(sline1, sline2);
        sign_res_q = Q6_Q_vcmp_gt_VuhVuh(sign_change, const_int16max);

        /* Use absolute values in calculations */
        n_abs = Q6_Vh_vabs_Vh_sat(sline1);
        d_abs = Q6_Vh_vabs_Vh_sat(sline2);

        /* Normalize: put denominator in range between 0.5 and 1.0 in signed type */
        d_norm_cnt = Q6_Vuh_vcl0_Vuh(d_abs);
        d_norm_cnt = Q6_Vh_vsub_VhVh(d_norm_cnt, const_1);
        d_norm = Q6_Vh_vasl_VhVh(d_abs, d_norm_cnt);

        /* Shift input range from [INPUT_MIN, INPUT_MAX] to [0, INPUT_MAX - INPUT_MIN] */
        input_shifted_v = Q6_Vh_vsub_VhVh(d_norm, input_min_v);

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
        c0_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp));
        c0_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp));

        c1_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp));
        c1_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp));

        c2_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp));
        c2_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp));

        c3_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp));
        c3_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp));

        c4_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp));
        c4_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp));

        x_even_v = Q6_Vw_vasl_VwR(d_norm, 16);

        /* Calculate polynomial values corresponding to even and odd elements of input vector */
        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c4_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c4_odd_v, d_norm);

        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c3_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c3_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, d_norm);

        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c2_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c2_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, d_norm);

        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c1_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c1_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, d_norm);

        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c0_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c0_odd_v);

        /* Add rounding factor to each result of polynomial calculation */
        y_even_v = Q6_Vw_vadd_VwVw(y_even_v, round_v);
        y_odd_v = Q6_Vw_vadd_VwVw(y_odd_v, round_v);

        /*
         * Shift right in order to achieve desired output format
         * ie. input_fmt = q15, coeffs_fmt = q23, output_fmt = q14 => shift_fact = 23 - 14 = 9)
         */
        y_even_v = Q6_Vw_vasr_VwR(y_even_v, 9);
        y_odd_v = Q6_Vw_vasr_VwR(y_odd_v, 9);

        /* Apply saturation sat16, store output and go to handle leftover */
        sout = Q6_Vh_vsat_VwVw(y_odd_v, y_even_v);

        /* sout is result of 1/d. Output is in Q14 */

        positive_result_v = Q6_Vh_vmpy_VhVh_s1_rnd_sat(n_abs, sout);

        shift_cnt = Q6_Vh_vsplat_R(OUTPUT_QFORMAT_VAL);
        shift_cnt = Q6_Vh_vsub_VhVh(shift_cnt, d_norm_cnt);

        positive_result_v = Q6_Vh_vlsr_VhVh(positive_result_v, shift_cnt);

        /* Prepare negative results */
        negative_result_v = Q6_V_vnot_V(positive_result_v);
        negative_result_v = Q6_Vh_vadd_VhVh_sat(negative_result_v, const_1);

        /* Handle negative results */
        sout = Q6_V_vmux_QVV(sign_res_q, negative_result_v, positive_result_v);

        /* Handle zero denominators - return saturation values */
        sout = Q6_V_vmux_QVV(zero_res_q, const_int16max, sout);

        /* Store output */
        *output_v_ptr++ = sout;

        /* Prepare sline1p and sline2p for next iteration */
        sline1p = sline1c;
        sline2p = sline2c;
    }

    /* Handle leftover elements. */
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(input1_v_ptr, leftover_size, VLEN)
                   ? sline1p
                   : *input1_v_ptr++);
        sline2c = (is_in_one_chunk(input2_v_ptr, leftover_size, VLEN)
                   ? sline2p
                   : *input2_v_ptr++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);

        /* Handle zero denominators - return saturation values */
        zero_res_q = Q6_Q_vcmp_eq_VhVh(sline2, const_zero);

        /* Handle result sign */
        sign_change = Q6_V_vxor_VV(sline1, sline2);
        sign_res_q = Q6_Q_vcmp_gt_VuhVuh(sign_change, const_int16max);

        /* Use absolute values in calculations */
        n_abs = Q6_Vh_vabs_Vh_sat(sline1);
        d_abs = Q6_Vh_vabs_Vh_sat(sline2);

        /* Normalize: put denominator in range between 0.5 and 1.0 in signed type */
        d_norm_cnt = Q6_Vuh_vcl0_Vuh(d_abs);
        d_norm_cnt = Q6_Vh_vsub_VhVh(d_norm_cnt, const_1);
        d_norm = Q6_Vh_vasl_VhVh(d_abs, d_norm_cnt);

        /* Shift input range from [INPUT_MIN, INPUT_MAX] to [0, INPUT_MAX - INPUT_MIN] */
        input_shifted_v = Q6_Vh_vsub_VhVh(d_norm, input_min_v);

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
        c0_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp));
        c0_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp));

        c1_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp));
        c1_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp));

        c2_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp));
        c2_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp));

        c3_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp));
        c3_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp));

        c4_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp));
        c4_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp));

        x_even_v = Q6_Vw_vasl_VwR(d_norm, 16);

        /* Calculate polynomial values corresponding to even and odd elements of input vector */
        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c4_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c4_odd_v, d_norm);

        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c3_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c3_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, d_norm);

        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c2_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c2_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, d_norm);

        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c1_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c1_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, d_norm);

        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c0_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c0_odd_v);

        /* Add rounding factor to each result of polynomial calculation */
        y_even_v = Q6_Vw_vadd_VwVw(y_even_v, round_v);
        y_odd_v = Q6_Vw_vadd_VwVw(y_odd_v, round_v);

        /*
         * Shift right in order to achieve desired output format
         * ie. input_fmt = q15, coeffs_fmt = q23, output_fmt = q14 => shift_fact = 23 - 14 = 9)
         */
        y_even_v = Q6_Vw_vasr_VwR(y_even_v, 9);
        y_odd_v = Q6_Vw_vasr_VwR(y_odd_v, 9);

        /* Apply saturation sat16 and store output */
        sout = Q6_Vh_vsat_VwVw(y_odd_v, y_even_v);

        /* sout is result of 1/d. Output is in Q14 */

        positive_result_v = Q6_Vh_vmpy_VhVh_s1_rnd_sat(n_abs, sout);

        shift_cnt = Q6_Vh_vsplat_R(OUTPUT_QFORMAT_VAL);
        shift_cnt = Q6_Vh_vsub_VhVh(shift_cnt, d_norm_cnt);

        positive_result_v = Q6_Vh_vlsr_VhVh(positive_result_v, shift_cnt);

        /* Prepare negative results */
        negative_result_v = Q6_V_vnot_V(positive_result_v);
        negative_result_v = Q6_Vh_vadd_VhVh_sat(negative_result_v, const_1);

        /* Handle negative results */
        sout = Q6_V_vmux_QVV(sign_res_q, negative_result_v, positive_result_v);

        /* Handle zero denominators - return saturation values */
        sout = Q6_V_vmux_QVV(zero_res_q, const_int16max, sout);

        /* Store output */
        vstu_variable(output_v_ptr, leftover_size, sout);
    }

    return 0;
}
