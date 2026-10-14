/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_tanh_ah.c

@brief
    Calculate polynomial approximation of the function below in
    fixed-point arithmetic using HVX instructions.

    Function: tanh(x)

    Function is approximated in specified input range from -4.0 to 4.0,
    where inputs and outputs are in Q13 and Q15 format, respectively.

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

#define BLOCK_SIZE       (8*1024/VLEN)  /* vector chunks */
#define L2FETCH_AHEAD    (BLOCK_SIZE)

/* Polynomial coefficients represented in fixed-point */
static const int32_t c0_coeffs[16] __attribute__((aligned(VLEN))) =
{
  20460290, 261627315, 371137132, 268522470,  49990478, -22881832,   -538882,        15,
         2,    489555,  22760422, -50786313,-271166244,-370914590,-257236571, -16570119,
};
static const int32_t c1_coeffs[16] __attribute__((aligned(VLEN))) =
{
 392390407, 513122768, 575907942, 500968721, 307975309, 228427710, 267118926, 268435882,
 268435562, 267239621, 228596927, 308778810, 503042934, 575765478, 510750759, 390579962,
};
static const int32_t c2_coeffs[16] __attribute__((aligned(VLEN))) =
{
 498623632, 706124124, 829694547, 641798740,  55153592,-242885336, -10234850,     27741,
    -13582,   9231035, 242079370, -57930920,-647373213,-829382049,-701732506,-495735830,
};
static const int32_t c3_coeffs[16] __attribute__((aligned(VLEN))) =
{
 180978536, 280173531, 347816613, 216780429,-280479713,-590955929,-197234957,-178568953,
-178707201,-194935650,-589893086,-277816965, 220938189, 347626318, 277915931, 179699451,
};
static const int32_t c4_coeffs[16] __attribute__((aligned(VLEN))) =
{
  80692685, 137672245, 182164062,  72367594,-435352092,-823767102, -13530735,   5552075,
  -4165743,   7263943, 822090630, 432293094, -76085546,-182025089,-136280154, -80013065,
};
static const int32_t c5_coeffs[16] __attribute__((aligned(VLEN))) =
{
  11007689,  20839770,  29630733,   1998185,-154100205,-299950097, 206852084, 164901184,
 161180080, 211933648,-299159322,-153047479,   2994684,  29600303,  20582360,  10899395,
};
static const int32_t c6_coeffs[16] __attribute__((aligned(VLEN))) =
{
    848110,   1791893,   2758186,  -1109643, -27868316, -58299626, 120047312,  45855536,
 -40772184,-122317855,  58093059,  27667339,    961396,  -2754487,  -1765461,   -838527,
};
static const int32_t c7_coeffs[16] __attribute__((aligned(VLEN))) =
{
     28397,     67273,    112856,   -119415,  -2092111,  -4812620,  22405619, -14180646,
 -16956443,  22836958,  -4789567,  -2075691,   -109971,    112664,     66111,     28033,
};

/**
 * @brief       Polynomial approximation of tanh(x) function.
 * @param[in]   input   Input array of 16-bit elements in Q13 format.
 * @param[out]  output  Output array of 16-bit elements in Q15 format.
 * @param[in]   length  Number of elements in input/output arrays.
 * @return      Returns 0 on successful execution. Otherwise -1.
 */
int32_t qhmath_hvx_tanh_ah(qhl_q13_t *restrict input, qhl_q15_t *restrict output, uint32_t size)
{
    HVX_Vector *input_v_ptr;
    HVX_UVector *output_v_ptr;
    HVX_Vector input_min_v;
    HVX_Vector input_shifted_v;
    HVX_Vector vlut_indexes_v;
    HVX_Vector round_v;
    HVX_Vector x_even_v;
    HVX_Vector y_even_v;
    HVX_Vector y_odd_v;
    HVX_Vector slinep;
    HVX_Vector slinec;
    HVX_Vector sline;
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
    HVX_VectorPair c5_coeff_l_vp, c5_coeff_h_vp, c5_coeff_d_vp;
    HVX_Vector c5_even_v, c5_odd_v;
    HVX_VectorPair c6_coeff_l_vp, c6_coeff_h_vp, c6_coeff_d_vp;
    HVX_Vector c6_even_v, c6_odd_v;
    HVX_VectorPair c7_coeff_l_vp, c7_coeff_h_vp, c7_coeff_d_vp;
    HVX_Vector c7_even_v, c7_odd_v;

    /* Check input arguments. Return error status if some argument has invalid value */
    if ((input == 0) || (output == 0) || (size == 0))
    {
        return -1;
    }

    input_v_ptr = (HVX_Vector *) input;
    output_v_ptr = (HVX_UVector *) output;

    /*
     * If input data is not aligned to HVX vector size, compose aligned vectors
     * from data loaded in slinep and slinec
     */
    slinep = *input_v_ptr++;

    /* Split 32-bit coefficients to lower and upper part in order to obtain them later with VLUT16. */
    c0_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c0_coeffs));
    c1_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c1_coeffs));
    c2_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c2_coeffs));
    c3_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c3_coeffs));
    c4_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c4_coeffs));
    c5_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c5_coeffs));
    c6_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c6_coeffs));
    c7_coeff_d_vp = Q6_Wuw_vzxt_Vuh(*((HVX_Vector *)c7_coeffs));

    round_v = Q6_V_vsplat_R(0x00004000);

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
            l2fetch(input_v_ptr + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
        }

        /* Process one vector at a time */
        for (int32_t j = 0; j < block; ++j)
        {
            slinec = *input_v_ptr++;

            /* Compose vector of input data from slinec and slinep */
            sline = Q6_V_valign_VVR(slinec, slinep, (size_t) input);

            /*
             * Shift input range from [INPUT_MIN, INPUT_MAX] to [0, INPUT_MAX - INPUT_MIN],
             * where INPUT_MIN and INPUT_MAX represent minimum and maximum of input range
             * in fixed-point and they are calculated as:
             * INPUT_MIN = input_min * 2^Q,
             * INPUT_MAX = input_max * 2^Q
             * Q is number from 0 to 15, depending on input format (i.e number 14 for Q1.14).
             * input_min and input_max are minimum and maximum of input range in floating-point.
             */
            input_shifted_v = Q6_Vh_vsub_VhVh(sline, input_min_v);

            /* Divide shifted input range when it is out-of-boundary */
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

            c5_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c5_coeff_h_vp), Q6_V_hi_W(c5_coeff_l_vp));
            c5_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c5_coeff_h_vp), Q6_V_hi_W(c5_coeff_l_vp));

            c6_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c6_coeff_h_vp), Q6_V_hi_W(c6_coeff_l_vp));
            c6_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c6_coeff_h_vp), Q6_V_hi_W(c6_coeff_l_vp));

            c7_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c7_coeff_h_vp), Q6_V_hi_W(c7_coeff_l_vp));
            c7_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c7_coeff_h_vp), Q6_V_hi_W(c7_coeff_l_vp));

            x_even_v = Q6_Vw_vasl_VwR(sline, 16);

            /* Calculate polynomial values corresponding to even and odd elements of input vector */
            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c7_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c7_odd_v, sline);

            y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
            y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c6_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c6_odd_v);

            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

            y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
            y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c5_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c5_odd_v);

            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

            y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
            y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c4_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c4_odd_v);

            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

            y_even_v = Q6_Vw_vasl_VwR(y_even_v,1);
            y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,1);
            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c3_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c3_odd_v);

            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

            y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
            y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c2_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c2_odd_v);

            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

            y_even_v = Q6_Vw_vasl_VwR(y_even_v,1);
            y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,1);
            y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c1_even_v);
            y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c1_odd_v);

            y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
            y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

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

            /* Apply saturation sat16, store output and go to the next whole vector */
            *output_v_ptr++ = Q6_Vh_vsat_VwVw(y_odd_v, y_even_v);

            /* Prepare slinep for next iteration */
            slinep = slinec;
        }
    }

    /* Handle last whole vector from input data */
    if (vectors_in_rounddown > 0)
    {
        slinec = is_aligned(input_v_ptr, VLEN) && leftover == 0 ? slinep : *input_v_ptr++;
        sline = Q6_V_valign_VVR(slinec, slinep, (size_t) input);

        /* Shift input range from [INPUT_MIN, INPUT_MAX] to [0, INPUT_MAX - INPUT_MIN] */
        input_shifted_v = Q6_Vh_vsub_VhVh(sline, input_min_v);

        /* Divide shifted input range when it is out-of-boundary */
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

        c5_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c5_coeff_h_vp), Q6_V_hi_W(c5_coeff_l_vp));
        c5_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c5_coeff_h_vp), Q6_V_hi_W(c5_coeff_l_vp));

        c6_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c6_coeff_h_vp), Q6_V_hi_W(c6_coeff_l_vp));
        c6_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c6_coeff_h_vp), Q6_V_hi_W(c6_coeff_l_vp));

        c7_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c7_coeff_h_vp), Q6_V_hi_W(c7_coeff_l_vp));
        c7_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c7_coeff_h_vp), Q6_V_hi_W(c7_coeff_l_vp));

        x_even_v = Q6_Vw_vasl_VwR(sline, 16);

        /* Calculate polynomial values corresponding to even and odd elements of input vector */
        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c7_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c7_odd_v, sline);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c6_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c6_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c5_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c5_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c4_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c4_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,1);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,1);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c3_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c3_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c2_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c2_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,1);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,1);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c1_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c1_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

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
        *output_v_ptr++ = Q6_Vh_vsat_VwVw(y_odd_v, y_even_v);

        slinep = slinec;
    }

    /* Handle leftover elements. */
    if (leftover > 0)
    {
        slinec = (is_in_one_chunk(input_v_ptr, leftover_size, VLEN)
                   ? slinep
                   : *input_v_ptr++);

        sline = Q6_V_valign_VVR(slinec, slinep, (size_t) input);

        /* Shift input range from [INPUT_MIN, INPUT_MAX] to [0, INPUT_MAX - INPUT_MIN] */
        input_shifted_v = Q6_Vh_vsub_VhVh(sline, input_min_v);

        /* Divide shifted input range when it is out-of-boundary */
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

        c5_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c5_coeff_h_vp), Q6_V_hi_W(c5_coeff_l_vp));
        c5_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c5_coeff_h_vp), Q6_V_hi_W(c5_coeff_l_vp));

        c6_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c6_coeff_h_vp), Q6_V_hi_W(c6_coeff_l_vp));
        c6_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c6_coeff_h_vp), Q6_V_hi_W(c6_coeff_l_vp));

        c7_even_v = Q6_Vh_vshuffe_VhVh(Q6_V_hi_W(c7_coeff_h_vp), Q6_V_hi_W(c7_coeff_l_vp));
        c7_odd_v = Q6_Vh_vshuffo_VhVh(Q6_V_hi_W(c7_coeff_h_vp), Q6_V_hi_W(c7_coeff_l_vp));

        x_even_v = Q6_Vw_vasl_VwR(sline, 16);

        /* Calculate polynomial values corresponding to even and odd elements of input vector */
        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c7_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(c7_odd_v, sline);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c6_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c6_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c5_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c5_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c4_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c4_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,1);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,1);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c3_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c3_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,2);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,2);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c2_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c2_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

        y_even_v = Q6_Vw_vasl_VwR(y_even_v,1);
        y_odd_v = Q6_Vw_vasl_VwR(y_odd_v,1);
        y_even_v = Q6_Vw_vadd_VwVw_sat(y_even_v, c1_even_v);
        y_odd_v = Q6_Vw_vadd_VwVw_sat(y_odd_v, c1_odd_v);

        y_even_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_even_v, x_even_v);
        y_odd_v = Q6_Vw_vmpyo_VwVh_s1_rnd_sat(y_odd_v, sline);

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

        /* Apply saturation sat16 and store output */
        sout = Q6_Vh_vsat_VwVw(y_odd_v, y_even_v);

        vstu_variable(output_v_ptr, leftover_size, sout);
    }

    return 0;
}
