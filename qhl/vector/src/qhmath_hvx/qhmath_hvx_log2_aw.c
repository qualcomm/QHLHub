/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_log2_aw.c

@brief
    Calculate polynomial approximation of the function below in
    fixed-point arithmetic using HVX instructions.

    Function: log2(x)

    Function is approximated in specified input range from 0.5 to 1.0,
    where inputs and outputs are in Q31 and Q28 format, respectively.

    Approximation is performed using the following method:

    1) Input range is split into 16 equidistant segments
    2) For each segment, Numpy’s polynomial package is used to find the best
       polynomial approximation of order N with the corresponding C0, C1, ..., Cn.
    3) VLUT instructions are used to select appropriate coefficients for each input sample
    4) Horner's method is used to compute polynomial values:
       f(x) = ((((Cn*x + Cn-1)*x + Cn-2)*x + ...)*x + C1)*x + C0

=============================================================================**/

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include <hexagon_types.h>
#include <stddef.h>

#define BLOCK_SIZE       (8*1024/256)  /* vector chunks */
#define L2FETCH_AHEAD    (BLOCK_SIZE)

/* Polynomial coefficients */
static const int32_t c0_coeffs[16] __attribute__((aligned(VLEN))) =
{
-1141200454,-1118667351,-1097288383,-1077050142,-1057676437,-1039023089,-1021261641,-1004513126,
-988390907,-972703354,-957615330,-943153199,-929229110,-915725220,-902729280,-890335482,
};
static const int32_t c1_coeffs[16] __attribute__((aligned(VLEN))) =
{
1879602128,1773365644,1678129700,1592689822,1514977670,1443739128,1379024958,1320659852,
1266810294,1216521363,1170039243,1127152889,1087347951,1050086966,1015434603, 983453241,
};
static const int32_t c2_coeffs[16] __attribute__((aligned(VLEN))) =
{
-1824354087,-1623965935,-1454238463,-1309934727,-1185228388,-1076387517,-982061042,-900696048,
-828743968,-764254150,-706969551,-656094918,-610575172,-569446893,-532485654,-499473382,
};
static const int32_t c3_coeffs[16] __attribute__((aligned(VLEN))) =
{
1180382552, 991354623, 840085468, 718205149, 618131108, 534974323, 466221430, 409501036,
 361426133, 320071759, 284769847, 254591966, 228562490, 205862403, 186149133, 169109910,
};
static const int32_t c4_coeffs[16] __attribute__((aligned(VLEN))) =
{
-1718227515,-1361533880,-1091849694,-885934425,-725296690,-598212356,-497974573,-418885198,
-354636057,-301593648,-258079853,-222275036,-192504015,-167444349,-146414832,-128824254,
};
static const int32_t c5_coeffs[16] __attribute__((aligned(VLEN))) =
{
2134120735,1595553422,1210848935, 932491814, 726178708, 570784482, 453857453, 365623806,
 296924871, 242492596, 199580078, 165592565, 138350209, 116217031,  98268936,  83740253,
};

/**
 * @brief       Polynomial approximation of log2(x) function.
 * @param[in]   input   Input array of 32-bit elements in Q31 format.
 * @param[out]  output  Output array of 32-bit elements in Q28 format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */
int32_t qhmath_hvx_log2_aw(qhlw_q31_t *restrict input, qhlw_q28_t *restrict output, uint32_t size)
{
    HVX_Vector *input_v_ptr;
    HVX_UVector *output_v_ptr;
    HVX_Vector input_min_v;
    HVX_Vector shift_in_h_v;
    HVX_Vector input_shifted_v;
    HVX_Vector vlut_indexes_v;
    HVX_Vector y_tmp_even_v;
    HVX_Vector y_tmp_odd_v;
    HVX_DV y_even_odd_dv;
    HVX_Vector sline1p;
    HVX_Vector sline1c;
    HVX_Vector sline1;
    HVX_Vector sline2;
    HVX_Vector sout;
    int32_t block;
    int32_t l2fetch_block;
    int32_t leftover = size & 63;
    int32_t vectors_in_rounddown = size / 64;
    int32_t leftover_size = leftover * sizeof(int32_t);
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
    HVX_VectorPair c5_coeff_l_vp, c5_coeff_h_vp, c5_coeff_d_vp;
    HVX_VectorPair c5_even_odd_vp;

    /* Check input arguments. Return error status if some argument has invalid value */
    if ((input == 0) || (output == 0) || (size == 0))
    {
        return -1;
    }

    input_v_ptr = (HVX_Vector *) input;
    output_v_ptr = (HVX_UVector *) output;

    /*
     * If input1 data is not aligned to HVX vector size, compose aligned vectors
     * from data loaded in sline1p and sline1c
     */
    sline1p = *input_v_ptr++;

    /* Split 32-bit coefficients to lower and upper part in order to obtain them later with VLUT16. */
    c0_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)(c0_coeffs)));
    c1_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)(c1_coeffs)));
    c2_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)(c2_coeffs)));
    c3_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)(c3_coeffs)));
    c4_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)(c4_coeffs)));
    c5_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)(c5_coeffs)));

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
            l2fetch(input_v_ptr + L2FETCH_AHEAD, 256, 255, l2fetch_block, 0);
        }

        /* Process two vectors at a time */
        for (int32_t j = 0; j < block; ++j)
        {
            sline1c = *input_v_ptr++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t)input);
            sline1p = sline1c;
            sline1c = *input_v_ptr++;
            sline2 = Q6_V_valign_VVR(sline1c, sline1p, (size_t)input);
            sline1p = sline1c;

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

            c5_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c5_coeff_d_vp), 0);
            c5_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c5_coeff_d_vp), 0);

            /* Compose vector of 32-bit coefficients from obtained vectors of lower and upper half words */
            c0_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp), 2);

            c1_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp), 2);

            c2_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp), 2);

            c3_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp), 2);

            c4_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp), 2);

            c5_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c5_coeff_h_vp), Q6_V_hi_W(c5_coeff_l_vp), 2);

            /* Calculate polynomial values */
            y_even_odd_dv.V.lo = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(c5_even_odd_vp), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.lo, Q6_V_lo_W(c5_even_odd_vp), sline1);
            y_even_odd_dv.V.hi = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(c5_even_odd_vp), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.hi, Q6_V_hi_W(c5_even_odd_vp), sline2);
            y_even_odd_dv.V.lo = Q6_Vw_vasr_VwR(y_even_odd_dv.V.lo,2);
            y_even_odd_dv.V.hi = Q6_Vw_vasr_VwR(y_even_odd_dv.V.hi,2);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c4_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.lo = Q6_Vw_vasr_VwR(y_even_odd_dv.V.lo,1);
            y_even_odd_dv.V.hi = Q6_Vw_vasr_VwR(y_even_odd_dv.V.hi,1);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c3_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,1);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,1);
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
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,1);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,1);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c0_even_odd_vp);

            /* Unaligned store and increment the pointers of output vectors */
            *output_v_ptr++ = y_even_odd_dv.V.lo;
            *output_v_ptr++ = y_even_odd_dv.V.hi;
        }
    }

    /* Handle last whole vector from input data */
    if (vectors_in_rounddown > 0)
    {
        sline1c = *input_v_ptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);
        sline1p = sline1c;

        sline1c = is_aligned(input_v_ptr, VLEN) && leftover == 0 ? sline1p : *input_v_ptr++;
        sline2 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);
        sline1p = sline1c;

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

        c5_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c5_coeff_d_vp), 0);
        c5_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c5_coeff_d_vp), 0);

        /* Compose vector of 32-bit coefficients from obtained vectors of lower and upper half words */
        c0_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp), 2);

        c1_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp), 2);

        c2_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp), 2);

        c3_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp), 2);

        c4_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp), 2);

        c5_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c5_coeff_h_vp), Q6_V_hi_W(c5_coeff_l_vp), 2);

        /* Calculate polynomial values */
        y_even_odd_dv.V.lo = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(c5_even_odd_vp), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.lo, Q6_V_lo_W(c5_even_odd_vp), sline1);
        y_even_odd_dv.V.hi = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(c5_even_odd_vp), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.hi, Q6_V_hi_W(c5_even_odd_vp), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasr_VwR(y_even_odd_dv.V.lo,2);
        y_even_odd_dv.V.hi = Q6_Vw_vasr_VwR(y_even_odd_dv.V.hi,2);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c4_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasr_VwR(y_even_odd_dv.V.lo,1);
        y_even_odd_dv.V.hi = Q6_Vw_vasr_VwR(y_even_odd_dv.V.hi,1);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c3_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,1);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,1);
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
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,1);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,1);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c0_even_odd_vp);

        /* Unaligned store and increment the pointers of output vectors */
        *output_v_ptr++ = y_even_odd_dv.V.lo;
        *output_v_ptr++ = y_even_odd_dv.V.hi;
    }

    /* Handle leftover elements. */
    if (leftover > 0)
    {
        if (leftover > 32)
        {
            /* Load 2 vectors */
            sline1c = *input_v_ptr++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);
            sline1p = sline1c;

            sline1c = (is_in_one_chunk(input_v_ptr, leftover_size-32*sizeof(int32_t), VLEN)
                       ? sline1p
                       : *input_v_ptr++);

            sline2 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);
        }
        else
        {
            /* Load only one vector */
            sline1c = (is_in_one_chunk(input_v_ptr, leftover_size, VLEN)
                       ? sline1p
                       : *input_v_ptr++);

            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

            sline2 = sline1;
        }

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

        c5_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c5_coeff_d_vp), 0);
        c5_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c5_coeff_d_vp), 0);

        /* Compose vector of 32-bit coefficients from obtained vectors of lower and upper half words */
        c0_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp), 2);

        c1_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp), 2);

        c2_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp), 2);

        c3_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp), 2);

        c4_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp), 2);

        c5_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c5_coeff_h_vp), Q6_V_hi_W(c5_coeff_l_vp), 2);

        /* Calculate polynomial values */
        y_even_odd_dv.V.lo = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(c5_even_odd_vp), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.lo, Q6_V_lo_W(c5_even_odd_vp), sline1);
        y_even_odd_dv.V.hi = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(c5_even_odd_vp), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.hi, Q6_V_hi_W(c5_even_odd_vp), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasr_VwR(y_even_odd_dv.V.lo,2);
        y_even_odd_dv.V.hi = Q6_Vw_vasr_VwR(y_even_odd_dv.V.hi,2);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c4_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasr_VwR(y_even_odd_dv.V.lo,1);
        y_even_odd_dv.V.hi = Q6_Vw_vasr_VwR(y_even_odd_dv.V.hi,1);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c3_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,1);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,1);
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
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,1);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,1);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c0_even_odd_vp);

        if (leftover > 32)
        {
            *output_v_ptr++ = y_even_odd_dv.V.lo;
            vstu_variable(output_v_ptr, leftover_size - 32 * sizeof(int32_t), y_even_odd_dv.V.hi);
        }
        else
        {
            sout = y_even_odd_dv.V.lo;
            vstu_variable(output_v_ptr, leftover_size, sout);
        }
    }

    return 0;
}
