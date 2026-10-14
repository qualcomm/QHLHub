/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_sigmoid_aw.c

@brief
    Calculate polynomial approximation of the function below in
    fixed-point arithmetic using HVX instructions.

    Function: 1.0/(exp(-x)+1.0)

    Function is approximated in specified input range from -8.0 to 8.0,
    where inputs and outputs are in Q28 and Q31 format, respectively.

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
1090877067,1332690002,1444810145,1343716463,1123749709,1050990750,1073254199,1073741828,
1073741821,1074178533,1096214989,1026380581, 806875056, 702521041, 811178427,1053641873,
};
static const int32_t c1_coeffs[16] __attribute__((aligned(VLEN))) =
{
 781685449,1023341713,1151727775,1004219126, 615994903, 457222906, 534487545, 536871427,
 536871285, 534739223, 458013735, 610658246, 999350803,1151923590,1027250050, 784444985,
};
static const int32_t c2_coeffs[16] __attribute__((aligned(VLEN))) =
{
 248077288, 351713786, 414798952, 322434427,  27622926,-121001383,  -4600652,     10187,
     -8410,   4072147, 120039750, -23017992,-319169051,-414906671,-353523814,-249177725,
};
static const int32_t c3_coeffs[16] __attribute__((aligned(VLEN))) =
{
  44971189,  69695747,  86939439,  54768335, -70094063,-147445475, -48719648, -44660444,
 -44670060, -48108456,-146797753, -72298325,  53552627,  86972340,  70161245,  45214899,
};
static const int32_t c4_coeffs[16] __attribute__((aligned(VLEN))) =
{
   5006964,   8550758,  11382567,   4651292, -27201005, -51368662,   -446156,    300416,
   -274042,     25720,  51107656,  27833147,  -4379966, -11388592,  -8622557,  -5039338,
};
static const int32_t c5_coeffs[16] __attribute__((aligned(VLEN))) =
{
    341095,    646257,    925666,     79662,  -4813985,  -9345643,   6625347,   5089149,
   5050816,   6797404,  -9282721,  -4922597,     43361,    926327,    652899,    343674,
};
static const int32_t c6_coeffs[16] __attribute__((aligned(VLEN))) =
{
     13123,     27741,     43078,    -16055,   -435267,   -907266,   1911589,    671693,
   -643565,  -1950381,    898863,    445620,     18751,    -43119,    -28082,    -13237,
};
static const int32_t c7_coeffs[16] __attribute__((aligned(VLEN))) =
{
       219,       519,       881,      -892,    -16336,    -37392,    178433,   -123315,
   -131512,    182151,    -36912,    -16759,      -977,       882,       527,       221,
};

/**
 * @brief       Polynomial approximation of 1.0/(exp(-x)+1.0) function.
 * @param[in]   input   Input array of 32-bit elements in Q28 format.
 * @param[out]  output  Output array of 32-bit elements in Q31 format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */
int32_t qhmath_hvx_sigmoid_aw(qhlw_q28_t *restrict input, qhlw_q31_t *restrict output, uint32_t size)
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
    HVX_VectorPair c6_coeff_l_vp, c6_coeff_h_vp, c6_coeff_d_vp;
    HVX_VectorPair c6_even_odd_vp;
    HVX_VectorPair c7_coeff_l_vp, c7_coeff_h_vp, c7_coeff_d_vp;
    HVX_VectorPair c7_even_odd_vp;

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
    c6_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)(c6_coeffs)));
    c7_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)(c7_coeffs)));

    /* Prepare vector of INPUT_MIN values, that is used later in shifting input range. */
    input_min_v = Q6_Vh_vsplat_R(-32768);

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

            input_shifted_v = Q6_Vuh_vlsr_VuhR(input_shifted_v, 1);

            /*
             * Scale input range from [0, INPUT_MAX - INPUT_MIN] to [0,15] in order
             * to get corresponding coefficient indexes. Prepare the indexes for VLUT
             * by shifting them left by 24. In a such a way byte that carry the index
             * will have zeroes in bits 4 to 7.
             * Both abovementioned steps are done at once by multiplying shifted
             * input vector with pre-calculated scale factor.
             */
            vlut_indexes_v = Q6_Vh_vmpy_VhRh_s1_rnd_sat(input_shifted_v, 0x0fff0fff);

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

            c6_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c6_coeff_d_vp), 0);
            c6_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c6_coeff_d_vp), 0);

            c7_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c7_coeff_d_vp), 0);
            c7_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c7_coeff_d_vp), 0);

            /* Compose vector of 32-bit coefficients from obtained vectors of lower and upper half words */
            c0_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp), 2);

            c1_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp), 2);

            c2_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp), 2);

            c3_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp), 2);

            c4_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp), 2);

            c5_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c5_coeff_h_vp), Q6_V_hi_W(c5_coeff_l_vp), 2);

            c6_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c6_coeff_h_vp), Q6_V_hi_W(c6_coeff_l_vp), 2);

            c7_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c7_coeff_h_vp), Q6_V_hi_W(c7_coeff_l_vp), 2);

            /* Calculate polynomial values */
            y_even_odd_dv.V.lo = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(c7_even_odd_vp), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.lo, Q6_V_lo_W(c7_even_odd_vp), sline1);
            y_even_odd_dv.V.hi = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(c7_even_odd_vp), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.hi, Q6_V_hi_W(c7_even_odd_vp), sline2);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c6_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c5_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c4_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c3_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c2_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c1_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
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

        input_shifted_v = Q6_Vuh_vlsr_VuhR(input_shifted_v, 1);

        /* Scale input range from [0, INPUT_MAX - INPUT_MIN] to [0,15] */
        vlut_indexes_v = Q6_Vh_vmpy_VhRh_s1_rnd_sat(input_shifted_v, 0x0fff0fff);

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

        c6_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c6_coeff_d_vp), 0);
        c6_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c6_coeff_d_vp), 0);

        c7_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c7_coeff_d_vp), 0);
        c7_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c7_coeff_d_vp), 0);

        /* Compose vector of 32-bit coefficients from obtained vectors of lower and upper half words */
        c0_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp), 2);

        c1_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp), 2);

        c2_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp), 2);

        c3_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp), 2);

        c4_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp), 2);

        c5_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c5_coeff_h_vp), Q6_V_hi_W(c5_coeff_l_vp), 2);

        c6_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c6_coeff_h_vp), Q6_V_hi_W(c6_coeff_l_vp), 2);

        c7_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c7_coeff_h_vp), Q6_V_hi_W(c7_coeff_l_vp), 2);

        /* Calculate polynomial values */
        y_even_odd_dv.V.lo = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(c7_even_odd_vp), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.lo, Q6_V_lo_W(c7_even_odd_vp), sline1);
        y_even_odd_dv.V.hi = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(c7_even_odd_vp), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.hi, Q6_V_hi_W(c7_even_odd_vp), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c6_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c5_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c4_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c3_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c2_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c1_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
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

        input_shifted_v = Q6_Vuh_vlsr_VuhR(input_shifted_v, 1);

        /* Scale input range from [0, INPUT_MAX - INPUT_MIN] to [0,15] */
        vlut_indexes_v = Q6_Vh_vmpy_VhRh_s1_rnd_sat(input_shifted_v, 0x0fff0fff);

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

        c6_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c6_coeff_d_vp), 0);
        c6_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c6_coeff_d_vp), 0);

        c7_coeff_l_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_lo_W(c7_coeff_d_vp), 0);
        c7_coeff_h_vp = Q6_Wh_vlut16_VbVhR(vlut_indexes_v, Q6_V_hi_W(c7_coeff_d_vp), 0);

        /* Compose vector of 32-bit coefficients from obtained vectors of lower and upper half words */
        c0_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp), 2);

        c1_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp), 2);

        c2_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp), 2);

        c3_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp), 2);

        c4_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp), 2);

        c5_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c5_coeff_h_vp), Q6_V_hi_W(c5_coeff_l_vp), 2);

        c6_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c6_coeff_h_vp), Q6_V_hi_W(c6_coeff_l_vp), 2);

        c7_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c7_coeff_h_vp), Q6_V_hi_W(c7_coeff_l_vp), 2);

        /* Calculate polynomial values */
        y_even_odd_dv.V.lo = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(c7_even_odd_vp), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.lo, Q6_V_lo_W(c7_even_odd_vp), sline1);
        y_even_odd_dv.V.hi = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(c7_even_odd_vp), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.hi, Q6_V_hi_W(c7_even_odd_vp), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c6_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c5_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c4_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c3_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c2_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c1_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), sline1);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), sline2);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,3);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,3);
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
