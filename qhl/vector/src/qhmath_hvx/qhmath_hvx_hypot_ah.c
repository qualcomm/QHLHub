/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_hypot_ah.c

@brief
    Calculate polynomial approximation of the function below in
    fixed-point arithmetic using HVX instructions.

    Function: sqrt(x*x + y*y)

    Function is approximated in specified input range from -1.0 to 1.0,
    where inputs and outputs are in Q15 and Q14 format, respectively.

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


/* Polynomial coefficients represented in fixed-point */
static const int32_t c0_coeffs[16] __attribute__((aligned(VLEN))) =
{
  13359916,  61551772,  80937502,  96098946, 109223544, 120999098, 131746612, 141719927,
 150953456, 159548151, 167869614, 175846310, 183358527, 190574709, 197534172, 204257459,
};
static const int32_t c1_coeffs[16] __attribute__((aligned(VLEN))) =
{
 540038112, 174383351, 132963033, 112053642,  98613833,  89028227,  81771919,  76020712,
  71373504,  67529959,  64183175,  61272637,  58762903,  56538163,  54546593,  52751351,
};
static const int32_t c2_coeffs[16] __attribute__((aligned(VLEN))) =
{
-546228430, -30406936, -13583630,  -8144968,  -5555878,  -4089680,  -3169714,  -2547187,
  -2108277,  -1785791,  -1533274,  -1334061,  -1176791,  -1048147,   -941258,   -851357,
};
static const int32_t c3_coeffs[16] __attribute__((aligned(VLEN))) =
{
 618867800,   8356652,   2209329,    944828,    500037,    300267,    196439,    136476,
     99599,     75533,     58588,     46462,     37699,     31085,     25984,     21981,
};
static const int32_t c4_coeffs[16] __attribute__((aligned(VLEN))) =
{
-1022153042,  -4042080,   -638532,   -195216,    -80238,    -39326,    -21723,    -13050,
     -8399,     -5703,     -3996,     -2889,     -2156,     -1646,     -1281,     -1013,
};

/**
 * @brief       hypot(x) function calculates hypotenuse of two vectors.
 * @param[in]   input   Input array of 16-bit elements in Q14 format.
 * @param[out]  output  Output array of 16-bit elements in Q14 format.
 * @param[in]   size  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */
int32_t qhmath_hvx_hypot_ah(int16_t *restrict input_1, int16_t *restrict input_2, int16_t *restrict output, uint32_t size)
{
    if ((input_1 == NULL) || (input_2 == NULL)
        || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr1 = (HVX_Vector *) input_1;
    HVX_Vector *iptr2 = (HVX_Vector *) input_2;
    HVX_UVector *optr = (HVX_UVector *) output;
    HVX_Vector sline1p, sline1c, sline1, sline2p, sline2c, sline2;
    HVX_Vector input_min_v;
    HVX_Vector input_shifted_v;
    HVX_Vector vlut_indexes_v;
    HVX_Vector round_v;
    HVX_Vector x_even_v;
    HVX_Vector y_even_v;
    HVX_Vector y_odd_v;
    HVX_Vector x, y, sum;
    HVX_Vector sout;
    int32_t block, l2fetch_block;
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

    sline1p = *iptr1++;
    sline2p = *iptr2++;

    /* Split 32-bit coefficients to lower and upper part in order to obtain them later with VLUT16. */
    c0_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c0_coeffs));
    c1_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c1_coeffs));
    c2_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c2_coeffs));
    c3_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c3_coeffs));
    c4_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c4_coeffs));

    round_v = Q6_V_vsplat_R(0x00004000);

    /* Prepare vector of INPUT_MIN values, that is used later in shifting input range. */
    input_min_v = Q6_Vh_vsplat_R(0);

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
            sline2c = *iptr2++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
            sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);
            /* Square the input vectors*/
            x = Q6_Vh_vmpy_VhVh_s1_rnd_sat(sline1, sline1);
            y = Q6_Vh_vmpy_VhVh_s1_rnd_sat(sline2, sline2);
            /* Shift Q15 into Q14 because x^2 is negative due to overflow*/
            x = Q6_Vh_vasr_VhR(x, 1);
            y = Q6_Vh_vasr_VhR(y, 1);
            /* Sum of x^2 and y^2 shifted */
            sum = Q6_Vuh_vadd_VuhVuh_sat(x, y);

            /* Calculate sqrt with local function*/
            /* Shift input range from [INPUT_MIN, INPUT_MAX] to [0, INPUT_MAX - INPUT_MIN] */
            input_shifted_v = Q6_Vh_vsub_VhVh(sum, input_min_v);

            /* Divide shifted input range when it is out-of-boundary */
            input_shifted_v = Q6_Vuh_vlsr_VuhR(input_shifted_v, 1);

            /* Scale input range from [0, INPUT_MAX - INPUT_MIN] to [0,15] */
            vlut_indexes_v = Q6_Vh_vmpy_VhRh_s1_rnd_sat(input_shifted_v, 0x1ffe1ffe);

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

            x_even_v = Q6_Vw_vasl_VwR(sum, 16);

            /* Calculate polynomial values corresponding to even and odd elements of input vector */
            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c4_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c4_odd_v, sum);

            y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
            y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c3_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c3_odd_v);

            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sum);

            y_even_v = Q6_Vw_vasl_VwR(y_even_v,4);
            y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,4);
            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c2_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c2_odd_v);

            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sum);

            y_even_v = Q6_Vw_vasl_VwR(y_even_v,5);
            y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,5);
            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c1_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c1_odd_v);

            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sum);

            y_even_v = Q6_Vw_vasl_VwR(y_even_v,4);
            y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,4);
            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c0_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c0_odd_v);

            /* Add rounding factor to each result of polynomial calculation */
            y_even_v = Q6_Vw_vadd_VwVw(y_even_v, round_v);
            y_odd_v = Q6_Vw_vadd_VwVw(y_odd_v, round_v);

            /*
             * Shift right in order to achieve desired output format
             * ie. input_fmt = q15, coeffs_fmt = q23, output_fmt = q14 => shift_fact = 23 - 14 = 9)
             */
            y_even_v = Q6_Vw_vasr_VwR(y_even_v, 15);
            y_odd_v = Q6_Vw_vasr_VwR(y_odd_v, 15);

            /* Apply saturation sat16, store output and go to handle leftover */
            *optr++ = Q6_Vh_vsat_VwVw(y_odd_v, y_even_v);

            sline1p = sline1c;
            sline2p = sline2c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr1, VLEN) && leftover == 0 ? sline1p : *iptr1++;
        sline2c = is_aligned(iptr2, VLEN) && leftover == 0 ? sline2p : *iptr2++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);

        /* Square the input vectors*/
        x = Q6_Vh_vmpy_VhVh_s1_rnd_sat(sline1, sline1);
        y = Q6_Vh_vmpy_VhVh_s1_rnd_sat(sline2, sline2);
        /* Shift Q15 into Q14 because x^2 is negative due to overflow*/
        x = Q6_Vh_vasr_VhR(x, 1);
        y = Q6_Vh_vasr_VhR(y, 1);
        /* Sum of x^2 and y^2 shifted */
        sum = Q6_Vuh_vadd_VuhVuh_sat(x, y);

        /* Calculate sqrt with local function*/
        /* Calculate sqrt with local function*/
        // qhmath_sqrt_vh_local((qhl_q14_t*)&sum, (qhl_q14_t *restrict)&sout, 64);
        /* Shift input range from [INPUT_MIN, INPUT_MAX] to [0, INPUT_MAX - INPUT_MIN] */
        input_shifted_v = Q6_Vh_vsub_VhVh(sum, input_min_v);

        /* Divide shifted input range when it is out-of-boundary */
        input_shifted_v = Q6_Vuh_vlsr_VuhR(input_shifted_v, 1);

        /* Scale input range from [0, INPUT_MAX - INPUT_MIN] to [0,15] */
        vlut_indexes_v = Q6_Vh_vmpy_VhRh_s1_rnd_sat(input_shifted_v, 0x1ffe1ffe);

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

        x_even_v = Q6_Vw_vasl_VwR(sum, 16);

        /* Calculate polynomial values corresponding to even and odd elements of input vector */
        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c4_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c4_odd_v, sum);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c3_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c3_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sum);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,4);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,4);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c2_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c2_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sum);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,5);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,5);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c1_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c1_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sum);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,4);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,4);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c0_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c0_odd_v);

        /* Add rounding factor to each result of polynomial calculation */
        y_even_v = Q6_Vw_vadd_VwVw(y_even_v, round_v);
        y_odd_v = Q6_Vw_vadd_VwVw(y_odd_v, round_v);

        /*
         * Shift right in order to achieve desired output format
         * ie. input_fmt = q15, coeffs_fmt = q23, output_fmt = q14 => shift_fact = 23 - 14 = 9)
         */
        y_even_v = Q6_Vw_vasr_VwR(y_even_v, 15);
        y_odd_v = Q6_Vw_vasr_VwR(y_odd_v, 15);

        /* Apply saturation sat16, store output and go to handle leftover */
        *optr++ = Q6_Vh_vsat_VwVw(y_odd_v, y_even_v);

        sline1p = sline1c;
        sline2p = sline2c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr1, leftover_size, VLEN)
                   ? sline1p
                   : *iptr1++);
        sline2c = (is_in_one_chunk(iptr2, leftover_size, VLEN)
                   ? sline2p
                   : *iptr2++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);

        /* Square the input vectors*/
        x = Q6_Vh_vmpy_VhVh_s1_rnd_sat(sline1, sline1);
        y = Q6_Vh_vmpy_VhVh_s1_rnd_sat(sline2, sline2);
        /* Shift Q15 into Q14 because x^2 is negative due to overflow*/
        x = Q6_Vh_vasr_VhR(x, 1);
        y = Q6_Vh_vasr_VhR(y, 1);
        /* Sum of x^2 and y^2 shifted */
        sum = Q6_Vuh_vadd_VuhVuh_sat(x, y);

        /* Calculate sqrt with local function*/
        /* Shift input range from [INPUT_MIN, INPUT_MAX] to [0, INPUT_MAX - INPUT_MIN] */
        input_shifted_v = Q6_Vh_vsub_VhVh(sum, input_min_v);

        /* Divide shifted input range when it is out-of-boundary */
        input_shifted_v = Q6_Vuh_vlsr_VuhR(input_shifted_v, 1);

        /* Scale input range from [0, INPUT_MAX - INPUT_MIN] to [0,15] */
        vlut_indexes_v = Q6_Vh_vmpy_VhRh_s1_rnd_sat(input_shifted_v, 0x1ffe1ffe);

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

        x_even_v = Q6_Vw_vasl_VwR(sum, 16);

        /* Calculate polynomial values corresponding to even and odd elements of input vector */
        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c4_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c4_odd_v, sum);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c3_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c3_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sum);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,4);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,4);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c2_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c2_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sum);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,5);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,5);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c1_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c1_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sum);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,4);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,4);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c0_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c0_odd_v);

        /* Add rounding factor to each result of polynomial calculation */
        y_even_v = Q6_Vw_vadd_VwVw(y_even_v, round_v);
        y_odd_v = Q6_Vw_vadd_VwVw(y_odd_v, round_v);

        /*
         * Shift right in order to achieve desired output format
         * ie. input_fmt = q15, coeffs_fmt = q23, output_fmt = q14 => shift_fact = 23 - 14 = 9)
         */
        y_even_v = Q6_Vw_vasr_VwR(y_even_v, 15);
        y_odd_v = Q6_Vw_vasr_VwR(y_odd_v, 15);

        /* Apply saturation sat16, store output and go to handle leftover */
        sout = Q6_Vh_vsat_VwVw(y_odd_v, y_even_v);

        vstu_variable(optr, leftover_size, sout);
    }

    return 0;
}
