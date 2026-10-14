/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_div_af.c

@brief
    Calculate polynomial approximation of the function below in
    floating-point arithmetic using HVX instructions.

    Function: den/num (calculate as den * 1/num)

    Function is approximated in specified input range from 1.0 to 2.0,
    where inputs and outputs are arrays of 32-bit float values.
    In order to cover whole 32-bit float range, denuminators are normalized
    to range 1.0 to 2.0 and outputs of inversion are multiplied with the same
    normalization factor as denuminators.

    Approximation is performed using the following method:

    1) Input range is split into 16 equidistant segments
    2) For each segment, Numpy’s polynomial package is used to find the best
       polynomial approximation of order N with the corresponding C0, C1, ..., Cn.
    3) VLUT instructions are used to select appropriate coefficients for each input sample
    4) Horner's method is used to compute polynomial values:
       f(x) = ((((Cn*x + Cn-1)*x + Cn-2)*x + ...)*x + C1)*x + C0

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>
#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

/* Coefficients in float representation */
static const float c0_coeffs[32] __attribute__((aligned(VLEN))) =
{
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
3.882601794814435,3.6625422144222575,3.464451548227971,3.2869700047974098,3.126105117815294,2.9797652947122333,2.846287833147896,2.7247270166228237,
2.614282526778659,2.5119448279766914,2.4168240690138916,2.3287715099556494,2.2470044371606255,2.1705097010458525,2.0993232550771013,2.032425103348979,
};
static const float c1_coeffs[32] __attribute__((aligned(VLEN))) =
{
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
-5.65213466274883,-5.029649818173625,-4.500359068222728,-4.051125252469975,-3.6643282495304743,-3.3293252513210945,-3.0377500909629918,-2.78384542029156,
-2.562751394984757,-2.3660481944625364,-2.1902579830702398,-2.033579850063907,-1.8932880190031018,-1.7665817851802996,-1.6526109646324616,-1.5489652830974667,
};
static const float c2_coeffs[32] __attribute__((aligned(VLEN))) =
{
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
3.6564123863772062,3.0693863078484034,2.5979108429264546,2.2188401136904137,1.90879196515026,1.6531365145318937,1.4408072849395228,1.2640160009581791,
1.1164726565567085,0.9904366133906549,0.8821387892416702,0.7892039810345458,0.7089644931002874,0.6390020714403465,0.5781761255999769,0.5246475096790261,
};
static const float c3_coeffs[32] __attribute__((aligned(VLEN))) =
{
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
-0.8868796162009371,-0.7023245532864408,-0.5623148115716742,-0.45568061400557225,-0.3728293181808119,-0.30778916969628956,-0.25624427383670373,-0.21520836864975557,
-0.18238585316003267,-0.1554651987039696,-0.133224398745864,-0.11484835534787588,-0.09954996553138899,-0.08667244996867919,-0.07585106425203664,-0.06663557250850614,
};

int32_t qhmath_hvx_div_af(
    float *restrict input_num,
    float *restrict input_den,
    float *restrict output,
    uint32_t size)
{
    HVX_Vector *d_input_v_ptr;
    HVX_Vector *n_input_v_ptr;
    HVX_UVector *output_v_ptr;
    HVX_Vector input_min_v_f;
    HVX_Vector input_shifted_v_qf32;
    HVX_Vector input_scaled_v_qf32;
    HVX_Vector scale_v;
    HVX_Vector const16_0_v_sf;
    HVX_Vector zero_v_sf;
    HVX_Vector mask_idx1_v, mask_idx2_v;
    HVX_Vector tmp_v, idx1_v, idx2_v;
    HVX_Vector output_v;
    HVX_Vector sline1p, sline1c, sline1, sline2p, sline2c, sline2;
    HVX_Vector sout;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 31;
    int32_t vectors_in_rounddown = size / 32;
    int32_t leftover_size = leftover * sizeof(float);
    HVX_DV c0_coeff_dv;
    HVX_VectorPair c0_coeff_vp;
    HVX_Vector c0_coeff_v;
    HVX_DV c1_coeff_dv;
    HVX_VectorPair c1_coeff_vp;
    HVX_Vector c1_coeff_v;
    HVX_DV c2_coeff_dv;
    HVX_VectorPair c2_coeff_vp;
    HVX_Vector c2_coeff_v;
    HVX_DV c3_coeff_dv;
    HVX_VectorPair c3_coeff_vp;
    HVX_Vector c3_coeff_v;
    HVX_Vector norm_factor;
    HVX_Vector exp;
    HVX_Vector signexp_mask;

    /* Check input arguments. Return error status if some argument has invalid value */
    if ((input_num == 0) || (input_den == 0) || (output == 0) || (size == 0))
    {
        return -1;
    }

    n_input_v_ptr = (HVX_Vector *) input_num;
    d_input_v_ptr = (HVX_Vector *) input_den;
    output_v_ptr = (HVX_UVector *) output;

    /*
     * If input data is not aligned to HVX vector size, compose aligned vectors
     * from data loaded in slinep and slinec
     */
    sline1p = *n_input_v_ptr++;
    sline2p = *d_input_v_ptr++;

    /*
     * Splat scale factor in order to be used later for finding indexes of coefficients.
     * Scale factor is represented in IEEE 16-bit floating-point format and it is
     * calculated using the following formula:
     *    scale_factor = (16.0 / (b0 - a0))
     * NOTE: Calculated value is slightly decreased in order to avoid out of bound
     *       indexes during VLUT lookup.
     */
    scale_v = Q6_V_vsplat_R(0x417ffffe);

    /*
     * Vector of zeroes used as neutral element in sf to qf32 conversions.
     * NOTE: Some of conversions (i.e conversion of scale factor and coefficients)
     *       can be avoided in real-time, but this is not done in order to don't
     *       sacrify code readibility in expense of insignificant performance improvement.
     */
    zero_v_sf = Q6_V_vzero();

    /* Set sign = 0, exp = 254, mant = 0 */
    exp = Q6_V_vsplat_R(0x7F000000);

    /* Set mask for sign and exponent */
    signexp_mask = Q6_V_vsplat_R(0xFF800000);

    /* Mask for extracting only 4 bits of mantissa */
    mask_idx1_v = Q6_V_vsplat_R(0x0000000F);
    mask_idx2_v = Q6_V_vsplat_R(0x00000010);

    /* 16.0 in IEEE 16-bit floating-point representation */
    const16_0_v_sf = Q6_V_vsplat_R(0x41800000);

    /*
     * Prepare vector of input_min values, that is used later in shifting input range.
     * input_min is low boundary of specified input range.
     */
    input_min_v_f = Q6_V_vsplat_R(0x3f800000);

    /* Convert scale factor from sf to q32. Use the same vector for both formats */
    scale_v = Q6_Vqf32_vadd_VsfVsf(scale_v, zero_v_sf);

    /* Load coefficients */
    c0_coeff_v = *((HVX_Vector *)(c0_coeffs));
    c1_coeff_v = *((HVX_Vector *)(c1_coeffs));
    c2_coeff_v = *((HVX_Vector *)(c2_coeffs));
    c3_coeff_v = *((HVX_Vector *)(c3_coeffs));

    /* Split 32-bit coefficients to lower and upper part in order to obtain them later with VLUT16. */
    c0_coeff_dv.VV = Q6_Wuw_vzxt_Vuh(c0_coeff_v);
    c1_coeff_dv.VV = Q6_Wuw_vzxt_Vuh(c1_coeff_v);
    c2_coeff_dv.VV = Q6_Wuw_vzxt_Vuh(c2_coeff_v);
    c3_coeff_dv.VV = Q6_Wuw_vzxt_Vuh(c3_coeff_v);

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
            l2fetch(d_input_v_ptr + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
            l2fetch(n_input_v_ptr + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
        }

        /* Process one vector at a time */
        for (int32_t j = 0; j < block; ++j)
        {
            sline1c = *n_input_v_ptr++;
            sline2c = *d_input_v_ptr++;

            /* Compose vector of input data from slinec and slinep */
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_num);
            sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_den);

            /* Calculate normalization factor */
            norm_factor = Q6_V_vand_VV(sline2, signexp_mask);
            norm_factor = Q6_Vw_vsub_VwVw(exp, norm_factor);

            /* Normalize denominators */
            sline2 = Q6_Vqf32_vmpy_VsfVsf(sline2, norm_factor);
            sline2 = Q6_Vsf_equals_Vqf32(sline2);

            /* Convert normalization factor and numerator to qf32 */
            norm_factor = Q6_Vqf32_vadd_VsfVsf(norm_factor, zero_v_sf);
            sline1 = Q6_Vqf32_vadd_VsfVsf(sline1, zero_v_sf);

            /* Shift input range from [input_min, input_max] to [0, input_max - input_min] */
            input_shifted_v_qf32 = Q6_Vqf32_vsub_VsfVsf(sline2, input_min_v_f);

            /*
             * Scale shifted input range from [0, input_max - input_min] to [0,16.0)
             * in order to get corresponding coefficient indexes
             */
            input_scaled_v_qf32 = Q6_Vqf32_vmpy_Vqf32Vqf32(input_shifted_v_qf32, scale_v);

            /*
             * VLUT 16 requires integer indexes. Shift scaled input range from [0,16.0)
             * to [16.0,32.0) in order to convert float indexes to integer values.
             * Float values, represented in IEEE 754, in range [16.0,32.0] have the
             * same exponent, which means 4 MSB of mantissa carry information about
             * integer index.
             */
            input_scaled_v_qf32 = Q6_Vqf32_vadd_Vqf32Vsf(input_scaled_v_qf32, const16_0_v_sf);

            /* Convert back from qf32 to sf in order to extract integer index */
            tmp_v = Q6_Vsf_equals_Vqf32(input_scaled_v_qf32);

            /* Only 4 MSB bits of mantissa represent segment index */
            idx1_v = Q6_Vuw_vlsr_VuwR(tmp_v, 19);

            idx1_v = Q6_V_vand_VV(idx1_v, mask_idx1_v);
            idx1_v = Q6_V_vor_VV(idx1_v, mask_idx2_v);
            idx2_v = Q6_Vw_vasl_VwR(idx1_v, 16);

            /* Obtain the polynomial coefficients from lookup table */
            c0_coeff_vp = Q6_Wh_vlut16_VbVhR(idx1_v, Q6_V_lo_W(c0_coeff_dv.VV), 1);
            c0_coeff_vp = Q6_Wh_vlut16or_WhVbVhR(c0_coeff_vp, idx2_v, Q6_V_hi_W(c0_coeff_dv.VV), 1);
            c1_coeff_vp = Q6_Wh_vlut16_VbVhR(idx1_v, Q6_V_lo_W(c1_coeff_dv.VV), 1);
            c1_coeff_vp = Q6_Wh_vlut16or_WhVbVhR(c1_coeff_vp, idx2_v, Q6_V_hi_W(c1_coeff_dv.VV), 1);
            c2_coeff_vp = Q6_Wh_vlut16_VbVhR(idx1_v, Q6_V_lo_W(c2_coeff_dv.VV), 1);
            c2_coeff_vp = Q6_Wh_vlut16or_WhVbVhR(c2_coeff_vp, idx2_v, Q6_V_hi_W(c2_coeff_dv.VV), 1);
            c3_coeff_vp = Q6_Wh_vlut16_VbVhR(idx1_v, Q6_V_lo_W(c3_coeff_dv.VV), 1);
            c3_coeff_vp = Q6_Wh_vlut16or_WhVbVhR(c3_coeff_vp, idx2_v, Q6_V_hi_W(c3_coeff_dv.VV), 1);

            /* Perform evaluation of polynomial using Horner's method */
            output_v = Q6_Vqf32_vmpy_VsfVsf(Q6_V_lo_W(c3_coeff_vp), sline2);
            output_v = Q6_Vqf32_vadd_Vqf32Vsf(output_v, Q6_V_lo_W(c2_coeff_vp));
            output_v = Q6_Vsf_equals_Vqf32(output_v);

            output_v = Q6_Vqf32_vmpy_VsfVsf(output_v, sline2);
            output_v = Q6_Vqf32_vadd_Vqf32Vsf(output_v, Q6_V_lo_W(c1_coeff_vp));
            output_v = Q6_Vsf_equals_Vqf32(output_v);

            output_v = Q6_Vqf32_vmpy_VsfVsf(output_v, sline2);
            output_v = Q6_Vqf32_vadd_Vqf32Vsf(output_v, Q6_V_lo_W(c0_coeff_vp));

            /* Multiply result by same normalization factor applied to input earlier */
            output_v = Q6_Vqf32_vmpy_Vqf32Vqf32(output_v, norm_factor);

            /* Calculate num * 1/den */
            output_v = Q6_Vqf32_vmpy_Vqf32Vqf32(output_v, sline1);

            /* Store results to the output buffer and convert from qf32 to sf */
            *output_v_ptr++ = Q6_Vsf_equals_Vqf32(output_v);

            /* Prepare slinep for next iteration */
            sline1p = sline1c;
            sline2p = sline2c;
        }
    }

    /* Handle last whole vector from input data */
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(n_input_v_ptr, VLEN) && leftover == 0 ? sline1p : *n_input_v_ptr++;
        sline2c = is_aligned(d_input_v_ptr, VLEN) && leftover == 0 ? sline2p : *d_input_v_ptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_num);
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_den);

        /* Calculate normalization factor */
        norm_factor = Q6_V_vand_VV(sline2, signexp_mask);
        norm_factor = Q6_Vw_vsub_VwVw(exp, norm_factor);

        /* Normalize denominators */
        sline2 = Q6_Vqf32_vmpy_VsfVsf(sline2, norm_factor);
        sline2 = Q6_Vsf_equals_Vqf32(sline2);

        /* Convert normalization factor and numerator to qf32 */
        norm_factor = Q6_Vqf32_vadd_VsfVsf(norm_factor, zero_v_sf);
        sline1 = Q6_Vqf32_vadd_VsfVsf(sline1, zero_v_sf);

        /* Shift input range from [input_min, input_max] to [0, input_max - input_min] */
        input_shifted_v_qf32 = Q6_Vqf32_vsub_VsfVsf(sline2, input_min_v_f);

        /* Scale shifted input range from [0, input_max - input_min] to [0,16.0) */
        input_scaled_v_qf32 = Q6_Vqf32_vmpy_Vqf32Vqf32(input_shifted_v_qf32, scale_v);

        /*
         * VLUT 16 requires integer indexes. Shift scaled input range from [0,16.0)
         * to [16.0,32.0) in order to convert float indexes to integer values.
         * Float values, represented in IEEE 754, in range [16.0,32.0] have the
         * same exponent, which means 4 MSB of mantissa carry information about
         * integer index.
         */
        input_scaled_v_qf32 = Q6_Vqf32_vadd_Vqf32Vsf(input_scaled_v_qf32, const16_0_v_sf);

        /* Convert back from qf32 to sf in order to extract integer index */
        tmp_v = Q6_Vsf_equals_Vqf32(input_scaled_v_qf32);

        /* Only 4 MSB bits of mantissa represent segment index */
        idx1_v = Q6_Vuw_vlsr_VuwR(tmp_v, 19);

        /* Ensure only 4 MSB bits of mantissa are used as indexes */
        idx1_v = Q6_V_vand_VV(idx1_v, mask_idx1_v);
        idx1_v = Q6_V_vor_VV(idx1_v, mask_idx2_v);
        idx2_v = Q6_Vw_vasl_VwR(idx1_v, 16);

        /* Obtain the polynomial coefficients from lookup table */
        c0_coeff_vp = Q6_Wh_vlut16_VbVhR(idx1_v, Q6_V_lo_W(c0_coeff_dv.VV), 1);
        c0_coeff_vp = Q6_Wh_vlut16or_WhVbVhR(c0_coeff_vp, idx2_v, Q6_V_hi_W(c0_coeff_dv.VV), 1);
        c1_coeff_vp = Q6_Wh_vlut16_VbVhR(idx1_v, Q6_V_lo_W(c1_coeff_dv.VV), 1);
        c1_coeff_vp = Q6_Wh_vlut16or_WhVbVhR(c1_coeff_vp, idx2_v, Q6_V_hi_W(c1_coeff_dv.VV), 1);
        c2_coeff_vp = Q6_Wh_vlut16_VbVhR(idx1_v, Q6_V_lo_W(c2_coeff_dv.VV), 1);
        c2_coeff_vp = Q6_Wh_vlut16or_WhVbVhR(c2_coeff_vp, idx2_v, Q6_V_hi_W(c2_coeff_dv.VV), 1);
        c3_coeff_vp = Q6_Wh_vlut16_VbVhR(idx1_v, Q6_V_lo_W(c3_coeff_dv.VV), 1);
        c3_coeff_vp = Q6_Wh_vlut16or_WhVbVhR(c3_coeff_vp, idx2_v, Q6_V_hi_W(c3_coeff_dv.VV), 1);

        /* Perform evaluation of polynomial using Horner's method */
        output_v = Q6_Vqf32_vmpy_VsfVsf(Q6_V_lo_W(c3_coeff_vp), sline2);
        output_v = Q6_Vqf32_vadd_Vqf32Vsf(output_v, Q6_V_lo_W(c2_coeff_vp));
        output_v = Q6_Vsf_equals_Vqf32(output_v);

        output_v = Q6_Vqf32_vmpy_VsfVsf(output_v, sline2);
        output_v = Q6_Vqf32_vadd_Vqf32Vsf(output_v, Q6_V_lo_W(c1_coeff_vp));
        output_v = Q6_Vsf_equals_Vqf32(output_v);

        output_v = Q6_Vqf32_vmpy_VsfVsf(output_v, sline2);
        output_v = Q6_Vqf32_vadd_Vqf32Vsf(output_v, Q6_V_lo_W(c0_coeff_vp));

        /* Multiply result by same normalization factor applied to input earlier */
        output_v = Q6_Vqf32_vmpy_Vqf32Vqf32(output_v, norm_factor);

        /* Calculate num * 1/den */
        output_v = Q6_Vqf32_vmpy_Vqf32Vqf32(output_v, sline1);

        /* Convert from qf32 to sf, store output and go to handle leftover */
        *output_v_ptr++ = Q6_Vsf_equals_Vqf32(output_v);

        sline1p = sline1c;
        sline2p = sline2c;
    }

    /* Handle leftover elements */
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(n_input_v_ptr, leftover_size, VLEN)
                   ? sline1p
                   : *n_input_v_ptr++);
        sline2c = (is_in_one_chunk(d_input_v_ptr, leftover_size, VLEN)
                   ? sline2p
                   : *d_input_v_ptr++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_num);
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_den);

        /* Calculate normalization factor */
        norm_factor = Q6_V_vand_VV(sline2, signexp_mask);
        norm_factor = Q6_Vw_vsub_VwVw(exp, norm_factor);

        /* Normalize denominators */
        sline2 = Q6_Vqf32_vmpy_VsfVsf(sline2, norm_factor);
        sline2 = Q6_Vsf_equals_Vqf32(sline2);

        /* Convert normalization factor and numerator to qf32 */
        norm_factor = Q6_Vqf32_vadd_VsfVsf(norm_factor, zero_v_sf);
        sline1 = Q6_Vqf32_vadd_VsfVsf(sline1, zero_v_sf);

        /* Shift input range from [input_min, input_max] to [0, input_max - input_min] */
        input_shifted_v_qf32 = Q6_Vqf32_vsub_VsfVsf(sline2, input_min_v_f);

        /* Scale shifted input range from [0, input_max - input_min] to [0,16.0) */
        input_scaled_v_qf32 = Q6_Vqf32_vmpy_Vqf32Vqf32(input_shifted_v_qf32, scale_v);

        /*
         * VLUT 16 requires integer indexes. Shift scaled input range from [0,16.0)
         * to [16.0,32.0) in order to convert float indexes to integer values.
         * Float values, represented in IEEE 754, in range [16.0,32.0] have the
         * same exponent, which means 4 MSB of mantissa carry information about
         * integer index.
         */
        input_scaled_v_qf32 = Q6_Vqf32_vadd_Vqf32Vsf(input_scaled_v_qf32, const16_0_v_sf);

        /* Convert back from qf32 to sf in order to extract integer index */
        tmp_v = Q6_Vsf_equals_Vqf32(input_scaled_v_qf32);

        /* Only 4 MSB bits of mantissa represent segment index */
        idx1_v = Q6_Vuw_vlsr_VuwR(tmp_v, 19);

        /* Ensure only 4 MSB bits of mantissa are used as indexes */
        idx1_v = Q6_V_vand_VV(idx1_v, mask_idx1_v);
        idx1_v = Q6_V_vor_VV(idx1_v, mask_idx2_v);
        idx2_v = Q6_Vw_vasl_VwR(idx1_v, 16);

        /* Obtain the polynomial coefficients from lookup table */
        c0_coeff_vp = Q6_Wh_vlut16_VbVhR(idx1_v, Q6_V_lo_W(c0_coeff_dv.VV), 1);
        c0_coeff_vp = Q6_Wh_vlut16or_WhVbVhR(c0_coeff_vp, idx2_v, Q6_V_hi_W(c0_coeff_dv.VV), 1);
        c1_coeff_vp = Q6_Wh_vlut16_VbVhR(idx1_v, Q6_V_lo_W(c1_coeff_dv.VV), 1);
        c1_coeff_vp = Q6_Wh_vlut16or_WhVbVhR(c1_coeff_vp, idx2_v, Q6_V_hi_W(c1_coeff_dv.VV), 1);
        c2_coeff_vp = Q6_Wh_vlut16_VbVhR(idx1_v, Q6_V_lo_W(c2_coeff_dv.VV), 1);
        c2_coeff_vp = Q6_Wh_vlut16or_WhVbVhR(c2_coeff_vp, idx2_v, Q6_V_hi_W(c2_coeff_dv.VV), 1);
        c3_coeff_vp = Q6_Wh_vlut16_VbVhR(idx1_v, Q6_V_lo_W(c3_coeff_dv.VV), 1);
        c3_coeff_vp = Q6_Wh_vlut16or_WhVbVhR(c3_coeff_vp, idx2_v, Q6_V_hi_W(c3_coeff_dv.VV), 1);

        /* Perform evaluation of polynomial using Horner's method */
        output_v = Q6_Vqf32_vmpy_VsfVsf(Q6_V_lo_W(c3_coeff_vp), sline2);
        output_v = Q6_Vqf32_vadd_Vqf32Vsf(output_v, Q6_V_lo_W(c2_coeff_vp));
        output_v = Q6_Vsf_equals_Vqf32(output_v);

        output_v = Q6_Vqf32_vmpy_VsfVsf(output_v, sline2);
        output_v = Q6_Vqf32_vadd_Vqf32Vsf(output_v, Q6_V_lo_W(c1_coeff_vp));
        output_v = Q6_Vsf_equals_Vqf32(output_v);

        output_v = Q6_Vqf32_vmpy_VsfVsf(output_v, sline2);
        output_v = Q6_Vqf32_vadd_Vqf32Vsf(output_v, Q6_V_lo_W(c0_coeff_vp));

        /* Multiply result by same normalization factor applied to input earlier */
        output_v = Q6_Vqf32_vmpy_Vqf32Vqf32(output_v, norm_factor);

        /* Calculate num * 1/den */
        output_v = Q6_Vqf32_vmpy_Vqf32Vqf32(output_v, sline1);

        /* Convert from qf32 to sf */
        sout = Q6_Vsf_equals_Vqf32(output_v);

        /* Store output */
        vstu_variable(output_v_ptr, leftover_size, sout);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
