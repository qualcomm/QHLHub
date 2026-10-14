/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_hypot_aw.c

@brief
    Calculate polynomial approximation of the function below in
    fixed-point arithmetic using HVX instructions.

    Function: sqrt(x*x + y*y)

    Function is approximated in specified input range from -1.0 to 1.0,
    where inputs and outputs are in Q31 and Q30 format, respectively.

    Approximation is performed using the following method:

    1) Input range is splitted into 16 equidistant segments
    2) For each segment it is found the best polynomial approximation of order N
       with the corresponding coefficients C0, C1, ..., Cn that are preobtained
       using NumPy polynomials package in Python
    3) Using VLUT instructions for an input vector the function finds
       appropriate coefficients
    4) The Horner's method is used to compute polynomial values:
       f(x) = ((((Cn*x + Cn-1)*x + Cn-2)*x + ...)*x + C1)*x + C0

=============================================================================**/

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include <hexagon_types.h>
#include <stddef.h>

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

/* Coefficients fixed-point */
static const int32_t c0_coeffs[16] __attribute__((aligned(VLEN))) =
{
  26977042, 123208569, 162269554, 193389568, 219848521, 243416965, 264631720, 284275686,
 302672119, 319907317, 336212399, 351933579, 367040592, 381430399, 395263422, 408607822,
};
static const int32_t c1_coeffs[16] __attribute__((aligned(VLEN))) =
{
1074272962, 348505820, 265252670, 222726759, 195969571, 177020364, 162841327, 151595247,
 142385839, 134717744, 128186361, 122461271, 117422177, 112993132, 109039362, 105478810,
};
static const int32_t c2_coeffs[16] __attribute__((aligned(VLEN))) =
{
-1077666409, -60696187, -26953270, -15990834, -10900323,  -8037639,  -6258208,  -5049741,
  -4184605,  -3544522,  -3053715,  -2662631,  -2347358,  -2091676,  -1879732,  -1701562,
};
static const int32_t c3_coeffs[16] __attribute__((aligned(VLEN))) =
{
1212124910,  16667701,   4358633,   1832201,    968538,    583320,    384536,    268986,
    196686,    149163,    116362,     92605,     75065,     61941,     51839,     43913,
};
static const int32_t c4_coeffs[16] __attribute__((aligned(VLEN))) =
{
-1988131099,  -8058656,  -1251983,   -373919,   -153432,    -75518,    -42162,    -25571,
    -16501,    -11205,     -7915,     -5750,     -4285,     -3274,     -2552,     -2023,
};

/**
 * @brief       hypot(x) function calculates hypotenuse of two vectors.
 * @param[in]   input   Input array of 32-bit elements in Q31 format.
 * @param[out]  output  Output array of 32-bit elements in Q30 format.
 * @param[in]   size  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */
int32_t qhmath_hvx_hypot_aw(int32_t *restrict input_1, int32_t *restrict input_2, int32_t *restrict output, uint32_t size)
{
    if ((input_1 == NULL) || (input_2 == NULL)
        || (output == NULL) || (size == 0))
    {
        return -1;
    }
    HVX_DV input_dv;
    HVX_Vector a0_v, shift_in_h_v, sub_x0_a0_h_v;
    HVX_Vector vlut_indexes_v;
    HVX_Vector y_tmp_even_v, y_tmp_odd_v;
    HVX_DV y_even_odd_dv;
    HVX_Vector *iptr1 = (HVX_Vector *) input_1;
    HVX_Vector *iptr2 = (HVX_Vector *) input_2;
    HVX_UVector *optr = (HVX_UVector *) output;
    HVX_Vector sline1p, sline1c, sline1, sline2p, sline2c, sline2;
    HVX_Vector x, y;
    HVX_Vector sout;
    int32_t block, l2fetch_block;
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

    sline1p = *iptr1++;
    sline2p = *iptr2++;

    /* Split 32b coefficients to lower and upper part.
       The upper part goes to the upper vector while the lower part goes to the lower vector of cx_coeff_d HVX_VectorPair (x: 0, 1, 2, 3, 4) */
    c0_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c0_coeffs));
    c1_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c1_coeffs));
    c2_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c2_coeffs));
    c3_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c3_coeffs));
    c4_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c4_coeffs));

    /* Create a0 vector, all elements have the same values which represent starting point of input range 8192 (0.5 in Q14 format) */
    a0_v = Q6_Vh_vsplat_R(0);

    for (int32_t i = vectors_in_rounddown - 1; i > 0; i -= BLOCK_SIZE)
    {
        block = Q6_R_min_RR(i, BLOCK_SIZE);
        l2fetch_block = Q6_R_min_RR(i - L2FETCH_AHEAD, BLOCK_SIZE);

        if (l2fetch_block > 0)
        {
            l2fetch(iptr1 + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
            l2fetch(iptr2 + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
        }

        for (int32_t j = 0; j < block; ++j)
        {
            sline1c = *iptr1++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
            sline1p = sline1c;

            sline2c = *iptr2++;
            sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);
            sline2p = sline2c;
            /* Square the input vectors*/
            x = Q6_Vw_vmpye_VwVuh(sline1, sline1);
            x = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(x, sline1, sline1);
            y = Q6_Vw_vmpye_VwVuh(sline2, sline2);
            y = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y, sline2, sline2);
            /* Shift Q31 into Q30 because next polynomial approximation */
            x = Q6_Vw_vasr_VwR(x, 1);
            y = Q6_Vw_vasr_VwR(y, 1);
            /* Sum of x^2 and y^2 shifted */
            input_dv.V.lo = Q6_Vuw_vadd_VuwVuw_sat(x, y);

            sline1c = *iptr1++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
            sline1p = sline1c;

            sline2c = *iptr2++;
            sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);
            sline2p = sline2c;
            /* Square the input vectors*/
            x = Q6_Vw_vmpye_VwVuh(sline1, sline1);
            x = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(x, sline1, sline1);
            y = Q6_Vw_vmpye_VwVuh(sline2, sline2);
            y = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y, sline2, sline2);
            /* Shift Q31 into Q30 because next polynomial approximation */
            x = Q6_Vw_vasr_VwR(x, 1);
            y = Q6_Vw_vasr_VwR(y, 1);
            /* Sum of x^2 and y^2 shifted */
            input_dv.V.hi = Q6_Vuw_vadd_VuwVuw_sat(x, y);

            /* Calculate sqrt with local function*/

            /* Take upper half-words */
            shift_in_h_v = Q6_Vh_vshuffo_VhVh(input_dv.V.hi, input_dv.V.lo);

            /* Subtraction each elements of input vectors by lower bound of the range (in our specific case lower bound is 0.5 or 8192 in q14)*/
            sub_x0_a0_h_v = Q6_Vh_vsub_VhVh(shift_in_h_v, a0_v);

            sub_x0_a0_h_v = Q6_Vuh_vlsr_VuhR(sub_x0_a0_h_v, 1);

            /* Scale input to substracted input in range [0, 65535] */
            vlut_indexes_v = Q6_Vh_vmpy_VhRh_s1_rnd_sat(sub_x0_a0_h_v, 0x1ffe1ffe);

            /* Find lower and upper part of 32b lookup coefficients */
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

            c0_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp), 2);

            c1_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp), 2);

            c2_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp), 2);

            c3_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp), 2);

            c4_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp), 2);

            y_even_odd_dv.V.lo = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(c4_even_odd_vp), input_dv.V.lo);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.lo, Q6_V_lo_W(c4_even_odd_vp), input_dv.V.lo);
            y_even_odd_dv.V.hi = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(c4_even_odd_vp), input_dv.V.hi);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.hi, Q6_V_hi_W(c4_even_odd_vp), input_dv.V.hi);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,2);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,2);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c3_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,4);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,4);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c2_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,5);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,5);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c1_even_odd_vp);

            y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
            y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
            y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
            y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
            y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,4);
            y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,4);
            y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c0_even_odd_vp);
            /* Unaligned store and increment the pointers of output vectors */
            *optr++ = y_even_odd_dv.V.lo;
            *optr++ = y_even_odd_dv.V.hi;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = *iptr1++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
        sline1p = sline1c;

        sline2c = *iptr2++;
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);
        sline2p = sline2c;
        /* Square the input vectors*/
        x = Q6_Vw_vmpye_VwVuh(sline1, sline1);
        x = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(x, sline1, sline1);
        y = Q6_Vw_vmpye_VwVuh(sline2, sline2);
        y = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y, sline2, sline2);
        /* Shift Q31 into Q30 because next polynomial approximation */
        x = Q6_Vw_vasr_VwR(x, 1);
        y = Q6_Vw_vasr_VwR(y, 1);
        /* Sum of x^2 and y^2 shifted */
        input_dv.V.lo = Q6_Vuw_vadd_VuwVuw_sat(x, y);

        sline1c = is_aligned(iptr1, VLEN) && leftover == 0 ? sline1p : *iptr1++;
        sline2c = is_aligned(iptr2, VLEN) && leftover == 0 ? sline2p : *iptr2++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);
        sline1p = sline1c;
        sline2p = sline2c;
        /* Square the input vectors*/
        x = Q6_Vw_vmpye_VwVuh(sline1, sline1);
        x = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(x, sline1, sline1);
        y = Q6_Vw_vmpye_VwVuh(sline2, sline2);
        y = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y, sline2, sline2);
        /* Shift Q31 into Q30 because next polynomial approximation */
        x = Q6_Vw_vasr_VwR(x, 1);
        y = Q6_Vw_vasr_VwR(y, 1);
        /* Sum of x^2 and y^2 shifted */
        input_dv.V.hi = Q6_Vuw_vadd_VuwVuw_sat(x, y);

        /* Calculate sqrt with local function*/

        /* Take upper half-words */
        shift_in_h_v = Q6_Vh_vshuffo_VhVh(input_dv.V.hi, input_dv.V.lo);

        /* Subtraction each elements of input vectors by lower bound of the range (in our specific case lower bound is 0.5 or 8192 in q14)*/
        sub_x0_a0_h_v = Q6_Vh_vsub_VhVh(shift_in_h_v, a0_v);

        sub_x0_a0_h_v = Q6_Vuh_vlsr_VuhR(sub_x0_a0_h_v, 1);

        /* Scale input to substracted input in range [0, 65535] */
        vlut_indexes_v = Q6_Vh_vmpy_VhRh_s1_rnd_sat(sub_x0_a0_h_v, 0x1ffe1ffe);

        /* Find lower and upper part of 32b lookup coefficients */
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

        c0_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp), 2);

        c1_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp), 2);

        c2_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp), 2);

        c3_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp), 2);

        c4_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp), 2);

        y_even_odd_dv.V.lo = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(c4_even_odd_vp), input_dv.V.lo);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.lo, Q6_V_lo_W(c4_even_odd_vp), input_dv.V.lo);
        y_even_odd_dv.V.hi = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(c4_even_odd_vp), input_dv.V.hi);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.hi, Q6_V_hi_W(c4_even_odd_vp), input_dv.V.hi);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,2);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,2);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c3_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,4);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,4);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c2_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,5);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,5);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c1_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,4);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,4);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c0_even_odd_vp);
        /* Unaligned store and increment the pointers of output vectors */
        *optr++ = y_even_odd_dv.V.lo;
        *optr++ = y_even_odd_dv.V.hi;

    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        if (leftover > 32)
        {
            // Load 2 vectors
            sline1c = *iptr1++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
            sline1p = sline1c;

            sline2c = *iptr2++;
            sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);
            sline2p = sline2c;

            /* Square the input vectors*/
            x = Q6_Vw_vmpye_VwVuh(sline1, sline1);
            x = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(x, sline1, sline1);
            y = Q6_Vw_vmpye_VwVuh(sline2, sline2);
            y = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y, sline2, sline2);
            /* Shift Q31 into Q30 because next polynomial approximation */
            x = Q6_Vw_vasr_VwR(x, 1);
            y = Q6_Vw_vasr_VwR(y, 1);
            /* Sum of x^2 and y^2 shifted */
            input_dv.V.lo = Q6_Vuw_vadd_VuwVuw_sat(x, y);

            sline1c = (is_in_one_chunk(iptr1, leftover_size-32*sizeof(int32_t), VLEN)
                       ? sline1p
                       : *iptr1++);
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);

            sline2c = (is_in_one_chunk(iptr2, leftover_size-32*sizeof(int32_t), VLEN)
                       ? sline2p
                       : *iptr2++);
            sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);

            /* Square the input vectors*/
            x = Q6_Vw_vmpye_VwVuh(sline1, sline1);
            x = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(x, sline1, sline1);
            y = Q6_Vw_vmpye_VwVuh(sline2, sline2);
            y = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y, sline2, sline2);
            /* Shift Q31 into Q30 because next polynomial approximation */
            x = Q6_Vw_vasr_VwR(x, 1);
            y = Q6_Vw_vasr_VwR(y, 1);
            /* Sum of x^2 and y^2 shifted */
            input_dv.V.hi = Q6_Vuw_vadd_VuwVuw_sat(x, y);

        }
        else
        {
            sline1c = (is_in_one_chunk(iptr1, leftover_size, VLEN)
                       ? sline1p
                       : *iptr1++);
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);

            sline2c = (is_in_one_chunk(iptr2, leftover_size, VLEN)
                       ? sline2p
                       : *iptr2++);
            sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);

            /* Square the input vectors*/
            x = Q6_Vw_vmpye_VwVuh(sline1, sline1);
            x = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(x, sline1, sline1);
            y = Q6_Vw_vmpye_VwVuh(sline2, sline2);
            y = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y, sline2, sline2);
            /* Shift Q31 into Q30 because next polynomial approximation */
            x = Q6_Vw_vasr_VwR(x, 1);
            y = Q6_Vw_vasr_VwR(y, 1);
            /* Sum of x^2 and y^2 shifted */
            input_dv.V.lo = Q6_Vuw_vadd_VuwVuw_sat(x, y);
            input_dv.V.hi = input_dv.V.lo;
        }


        /* Take upper half-words from vectors *input1_ptr & *input2_ptr */
        shift_in_h_v = Q6_Vh_vshuffo_VhVh(input_dv.V.hi, input_dv.V.lo);

        /* Subtraction each elements of input vectors by lower bound of the range (in our specific case lower bound is 0.5 or 8192 in q14)*/
        sub_x0_a0_h_v = Q6_Vh_vsub_VhVh(shift_in_h_v, a0_v);

        sub_x0_a0_h_v = Q6_Vuh_vlsr_VuhR(sub_x0_a0_h_v, 1);

        /* Scale input to substracted input in range [0, 65535] */
        vlut_indexes_v = Q6_Vh_vmpy_VhRh_s1_rnd_sat(sub_x0_a0_h_v, 0x1ffe1ffe);

        /* Find lower and upper part of 32b lookup coefficients */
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

        c0_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c0_coeff_h_vp), Q6_V_hi_W(c0_coeff_l_vp), 2);

        c1_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c1_coeff_h_vp), Q6_V_hi_W(c1_coeff_l_vp), 2);

        c2_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c2_coeff_h_vp), Q6_V_hi_W(c2_coeff_l_vp), 2);

        c3_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c3_coeff_h_vp), Q6_V_hi_W(c3_coeff_l_vp), 2);

        c4_even_odd_vp = Q6_W_vdeal_VVR(Q6_V_hi_W(c4_coeff_h_vp), Q6_V_hi_W(c4_coeff_l_vp), 2);

        y_even_odd_dv.V.lo = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(c4_even_odd_vp), input_dv.V.lo);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.lo, Q6_V_lo_W(c4_even_odd_vp), input_dv.V.lo);
        y_even_odd_dv.V.hi = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(c4_even_odd_vp), input_dv.V.hi);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_even_odd_dv.V.hi, Q6_V_hi_W(c4_even_odd_vp), input_dv.V.hi);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,2);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,2);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c3_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,4);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,4);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c2_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,5);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,5);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c1_even_odd_vp);

        y_tmp_even_v = Q6_Vw_vmpye_VwVuh(Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
        y_even_odd_dv.V.lo = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_even_v, Q6_V_lo_W(y_even_odd_dv.VV), input_dv.V.lo);
        y_tmp_odd_v = Q6_Vw_vmpye_VwVuh(Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
        y_even_odd_dv.V.hi = Q6_Vw_vmpyoacc_VwVwVh_s1_rnd_sat_shift(y_tmp_odd_v, Q6_V_hi_W(y_even_odd_dv.VV), input_dv.V.hi);
        y_even_odd_dv.V.lo = Q6_Vw_vasl_VwR(y_even_odd_dv.V.lo,4);
        y_even_odd_dv.V.hi = Q6_Vw_vasl_VwR(y_even_odd_dv.V.hi,4);
        y_even_odd_dv.VV = Q6_Ww_vadd_WwWw_sat(y_even_odd_dv.VV, c0_even_odd_vp);
        /* Unaligned store and increment the pointers of output vectors */
        if (leftover > 32)
        {
            *optr++ = y_even_odd_dv.V.lo;
            vstu_variable(optr, leftover_size-32*sizeof(int32_t), y_even_odd_dv.V.hi);
        }
        else
        {
            sout = y_even_odd_dv.V.lo;
            vstu_variable(optr, leftover_size, sout);
        }
    }

    return 0;
}
