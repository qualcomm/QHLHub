/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_div_ahf.c

@brief
    Calculate polynomial approximation of the function below in
    floating-point arithmetic using HVX instructions.

    Function: den/num (calculate as den * 1/num)

    Function is approximated in specified input range from 1.0 to 2.001953125,
    where inputs and outputs are arrays of 16-bit float values.
    In order to cover whole 16-bit float range, denuminators are normalized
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

#if __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79

#include <stddef.h>
#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

/*
 * Polynomial coefficients packed in specific format (adding zeros on some places)
 * in order to easier manipulate with them later using VLUT instructions
 */
static const float c0_coeffs[32] __attribute__((aligned(VLEN))) =
{
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
3.8807721943716516,3.6618209528616856,3.4657742282097708,3.2853461610022414,3.1229570908314015,2.976379865829892,2.8438614274889833,2.723793061029549,
2.613859154046634,2.5119508509784287,2.4167270706641473,2.3286721812015188,2.2462659531748064,2.1692490555028736,2.0981551828382417,2.0319234960945,
};
static const float c1_coeffs[32] __attribute__((aligned(VLEN))) =
{
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
-5.646783581176797,-5.027704168781284,-4.5037889029173535,-4.0470997487793445,-3.6569569537789364,-3.3217563552211695,-3.03258650196419,-2.781935505534812,
-2.5619261358961922,-2.3660577978107398,-2.190083163030879,-2.033405493468989,-1.8920413948588666,-1.7645298754188785,-1.6507730169513504,-1.5482028127706613,
};
static const float c2_coeffs[32] __attribute__((aligned(VLEN))) =
{
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
3.6511964773849632,3.0676375988553106,2.6008750952258324,2.215514199159397,1.9030391013295935,1.6474963735373633,1.4371447652517673,1.2627141904289978,
1.11593649827749,0.9904415490260164,0.882033772823834,0.7891019704346331,0.7082630629776306,0.6378888508693012,0.5772121720355701,0.524261196551401,
};
static const float c3_coeffs[32] __attribute__((aligned(VLEN))) =
{
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,       0.0,
-0.8851851956149304,-0.7018008948429424,-0.5631686602024177,-0.4547647803673564,-0.37133287830029976,-0.3063883382130307,-0.255378412302572,-0.2149126167280633,
-0.18226975346347984,-0.15546600267845986,-0.13320337246909697,-0.11482846255803722,-0.0994184164975366,-0.08647114157420362,-0.07568254923048714,-0.06657033258736733,
};

int32_t qhmath_hvx_div_ahf(
    __fp16 *restrict input_num,
    __fp16 *restrict input_den,
    __fp16 *restrict output,
    uint32_t size)
{
    HVX_Vector *d_input_v_ptr;
    HVX_Vector *n_input_v_ptr;
    HVX_UVector *output_v_ptr;
    HVX_Vector input_min_v_hf;
    HVX_Vector input_shifted_v_hf;
    HVX_Vector input_scaled_v;
    HVX_VectorPair input_vp_qf32, input_n_vp_qf32;
    HVX_Vector mask_idx1_v, mask_idx2_v;
    HVX_Vector const16_0_v_hf;
    HVX_Vector zero_v_hf, one_v_hf;
    HVX_Vector tmp_v;
    HVX_Vector idx1_v, idx2_v;
    HVX_Vector scale_v;
    HVX_DV output_dv;
    HVX_Vector sline1p, sline1c, sline1, sline2p, sline2c, sline2;
    HVX_Vector sout;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 63;
    int32_t vectors_in_rounddown = size / 64;
    int32_t leftover_size = leftover * sizeof(__fp16);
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
    HVX_VectorPair norm_factor_qf32;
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
      *    scale_factor = (convert_sf_to_hf) (16.0 / (b0 - a0))
      * NOTE: Calculated value is slightly decreased in order to avoid out of bound
      *       indexes during VLUT lookup.
      */
    scale_v = Q6_Vh_vsplat_R(0x4bfb);

    /* Vector of ones used as mpy neutral element in conversions from hf vector to qf32 vector pair */
    one_v_hf = Q6_Vh_vsplat_R(0x3c00);

    /*
     * Vector of zeroes used as neutral element in hf to qf16 conversions.
     * NOTE: Some of conversions (i.e conversion of scale factor and coefficients)
     *       can be avoided in real-time, but this is not done in order to don't
     *       sacrify code readibility in expense of insignificant performance improvement.
     */
    zero_v_hf = Q6_V_vzero();

    /* Set sign = 0, exp = 30, mant = 0 */
    exp = Q6_Vh_vsplat_R(0x7800);

    /* Set mask for sign and exponent */
    signexp_mask = Q6_Vh_vsplat_R(0xFC00);

    /* Mask for extracting only 4 bits of mantissa */
    mask_idx1_v = Q6_Vh_vsplat_R(0x000F);

    mask_idx2_v = Q6_V_vsplat_R(0x00001010);

    /* 16.0 in IEEE 16-bit floating-point representation */
    const16_0_v_hf = Q6_Vh_vsplat_R(0x4c00);

    /*
     * Prepare vector of input_min values, that is used later in shifting input range.
     * input_min is low boundary of specified input range.
     */
    input_min_v_hf = Q6_Vh_vsplat_R(0x3c00);

    /* Convert scale factor from hf to q16. Use the same vector for both formats */
    scale_v = Q6_Vqf16_vadd_VhfVhf(scale_v, zero_v_hf);

    /* Load coefficients */
    c0_coeff_v = *((HVX_Vector *)(c0_coeffs));
    c1_coeff_v = *((HVX_Vector *)(c1_coeffs));
    c2_coeff_v = *((HVX_Vector *)(c2_coeffs));
    c3_coeff_v = *((HVX_Vector *)(c3_coeffs));

    /* Convert coefficients from hf to qf32 format. Use the same vector for both representations */
    c0_coeff_v = Q6_Vqf32_vadd_VsfVsf(c0_coeff_v, zero_v_hf);
    c1_coeff_v = Q6_Vqf32_vadd_VsfVsf(c1_coeff_v, zero_v_hf);
    c2_coeff_v = Q6_Vqf32_vadd_VsfVsf(c2_coeff_v, zero_v_hf);
    c3_coeff_v = Q6_Vqf32_vadd_VsfVsf(c3_coeff_v, zero_v_hf);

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
            norm_factor = Q6_Vh_vsub_VhVh(exp, norm_factor);

            /* Normalize denominators */
            sline2 = Q6_Vqf16_vmpy_VhfVhf(sline2, norm_factor);

            /* Convert normalization factor to qf32 */
            norm_factor_qf32 = Q6_Wqf32_vmpy_VhfVhf(norm_factor, one_v_hf);

            /* Shift input range from [input_min, input_max] to [0, input_max - input_min] */
            tmp_v = Q6_Vh_vdeal_Vh(sline2);
            input_shifted_v_hf = Q6_Vqf16_vsub_Vqf16Vhf(tmp_v, input_min_v_hf);

            /*
             * Scale shifted input range from [0, input_max - input_min] to [0,16.0)
             * in order to get corresponding coefficient indexes
             */
            input_scaled_v = Q6_Vqf16_vmpy_Vqf16Vqf16(input_shifted_v_hf, scale_v);

            /*
             * VLUT 16 requires integer indexes. Shift scaled input range from [0,16.0)
             * to [16.0,32.0) in order to convert float indexes to integer values.
             * Float values, represented in IEEE 754, in range [16.0,32.0] have the
             * same exponent, which means 4 MSB of mantissa carry information about
             * integer index.
             */
            /* Use the same input_scaled_v vector for hf and qf16 representation */
            input_scaled_v = Q6_Vqf16_vadd_Vqf16Vhf(input_scaled_v, const16_0_v_hf);

            /* Convert back from qf16 to hf in order to extract integer index  */
            tmp_v =  Q6_Vhf_equals_Vqf16(input_scaled_v);

            /* Only 4 MSB bits of mantissa represent segment index */
            idx1_v = Q6_Vuh_vlsr_VuhR(tmp_v, 6);

            /* Ensure only 4 MSB bits of mantissa are used as indexes */
            idx1_v = Q6_V_vand_VV(idx1_v, mask_idx1_v);

            idx1_v = Q6_Vb_vshuff_Vb(idx1_v);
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

            /* Convert inputs from hf vector to qf32 vector pair for Horner's method*/
            input_vp_qf32 = Q6_Wqf32_vmpy_Vqf16Vhf(sline2, one_v_hf);
            input_n_vp_qf32 = Q6_Wqf32_vmpy_VhfVhf(sline1, one_v_hf);

            /* Perform evaluation of polynomial using Horner's method */
            output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(Q6_V_lo_W(c3_coeff_vp), Q6_V_lo_W(input_vp_qf32));
            output_dv.V.lo = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(c2_coeff_vp));
            output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(input_vp_qf32));
            output_dv.V.lo = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(c1_coeff_vp));
            output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(input_vp_qf32));
            output_dv.V.lo = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(c0_coeff_vp));

            output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(Q6_V_hi_W(c3_coeff_vp), Q6_V_hi_W(input_vp_qf32));
            output_dv.V.hi = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(c2_coeff_vp));
            output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(input_vp_qf32));
            output_dv.V.hi = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(c1_coeff_vp));
            output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(input_vp_qf32));
            output_dv.V.hi = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(c0_coeff_vp));

            /* Multiply result by same normalization factor applied to input earlier */
            output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(norm_factor_qf32));
            output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(norm_factor_qf32));

            /* Calculate num * 1/den */
            output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(input_n_vp_qf32));
            output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(input_n_vp_qf32));

            /* Store results to the output buffer and convert from qf16 to hf */
            *output_v_ptr++ = Q6_Vhf_equals_Wqf32(output_dv.VV);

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
        norm_factor = Q6_Vh_vsub_VhVh(exp, norm_factor);

        /* Normalize denominators */
        sline2 = Q6_Vqf16_vmpy_VhfVhf(sline2, norm_factor);

        /* Convert normalization factor to qf32 */
        norm_factor_qf32 = Q6_Wqf32_vmpy_VhfVhf(norm_factor, one_v_hf);

        /* Shift input range from [input_min, input_max] to [0, input_max - input_min] */
        tmp_v = Q6_Vh_vdeal_Vh(sline2);
        input_shifted_v_hf = Q6_Vqf16_vsub_Vqf16Vhf(tmp_v, input_min_v_hf);

        /*
         * Scale shifted input range from [0, input_max - input_min] to [0,16.0)
         * in order to get corresponding coefficient indexes
         */
        input_scaled_v = Q6_Vqf16_vmpy_Vqf16Vqf16(input_shifted_v_hf, scale_v);

        /*
         * VLUT 16 requires integer indexes. Shift scaled input range from [0,16.0)
         * to [16.0,32.0) in order to convert float indexes to integer values.
         * Float values, represented in IEEE 754, in range [16.0,32.0] have the
         * same exponent, which means 4 MSB of mantissa carry information about
         * integer index.
         */
        /* Use the same input_scaled_v vector for hf and qf16 representation */
        input_scaled_v = Q6_Vqf16_vadd_Vqf16Vhf(input_scaled_v, const16_0_v_hf);

        /* Convert back from qf16 to hf in order to extract integer index  */
        tmp_v =  Q6_Vhf_equals_Vqf16(input_scaled_v);

        /* Only 4 MSB bits of mantissa represent segment index */
        idx1_v = Q6_Vuh_vlsr_VuhR(tmp_v, 6);

        /* Ensure only 4 MSB bits of mantissa are used as indexes */
        idx1_v = Q6_V_vand_VV(idx1_v, mask_idx1_v);

        idx1_v = Q6_Vb_vshuff_Vb(idx1_v);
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

        /* Convert inputs from hf vector to qf32 vector pair for Horner's method*/
        input_vp_qf32 = Q6_Wqf32_vmpy_Vqf16Vhf(sline2, one_v_hf);
        input_n_vp_qf32 = Q6_Wqf32_vmpy_VhfVhf(sline1, one_v_hf);

        /* Perform evaluation of polynomial using Horner's method */
        output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(Q6_V_lo_W(c3_coeff_vp), Q6_V_lo_W(input_vp_qf32));
        output_dv.V.lo = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(c2_coeff_vp));
        output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(input_vp_qf32));
        output_dv.V.lo = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(c1_coeff_vp));
        output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(input_vp_qf32));
        output_dv.V.lo = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(c0_coeff_vp));

        output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(Q6_V_hi_W(c3_coeff_vp), Q6_V_hi_W(input_vp_qf32));
        output_dv.V.hi = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(c2_coeff_vp));
        output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(input_vp_qf32));
        output_dv.V.hi = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(c1_coeff_vp));
        output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(input_vp_qf32));
        output_dv.V.hi = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(c0_coeff_vp));

        /* Multiply result by same normalization factor applied to input earlier */
        output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(norm_factor_qf32));
        output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(norm_factor_qf32));

        /* Calculate num * 1/den */
        output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(input_n_vp_qf32));
        output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(input_n_vp_qf32));

        /* Store results to the output buffer and convert from qf16 to hf */
        *output_v_ptr++ = Q6_Vhf_equals_Wqf32(output_dv.VV);

        /* Prepare slinep for next iteration */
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
        norm_factor = Q6_Vh_vsub_VhVh(exp, norm_factor);

        /* Normalize denominators */
        sline2 = Q6_Vqf16_vmpy_VhfVhf(sline2, norm_factor);

        /* Convert normalization factor to qf32 */
        norm_factor_qf32 = Q6_Wqf32_vmpy_VhfVhf(norm_factor, one_v_hf);

        /* Shift input range from [input_min, input_max] to [0, input_max - input_min] */
        tmp_v = Q6_Vh_vdeal_Vh(sline2);
        input_shifted_v_hf = Q6_Vqf16_vsub_Vqf16Vhf(tmp_v, input_min_v_hf);

        /*
         * Scale shifted input range from [0, input_max - input_min] to [0,16.0)
         * in order to get corresponding coefficient indexes
         */
        input_scaled_v = Q6_Vqf16_vmpy_Vqf16Vqf16(input_shifted_v_hf, scale_v);

        /*
         * VLUT 16 requires integer indexes. Shift scaled input range from [0,16.0)
         * to [16.0,32.0) in order to convert float indexes to integer values.
         * Float values, represented in IEEE 754, in range [16.0,32.0] have the
         * same exponent, which means 4 MSB of mantissa carry information about
         * integer index.
         */
        /* Use the same input_scaled_v vector for hf and qf16 representation */
        input_scaled_v = Q6_Vqf16_vadd_Vqf16Vhf(input_scaled_v, const16_0_v_hf);

        /* Convert back from qf16 to hf in order to extract integer index  */
        tmp_v =  Q6_Vhf_equals_Vqf16(input_scaled_v);

        /* Only 4 MSB bits of mantissa represent segment index */
        idx1_v = Q6_Vuh_vlsr_VuhR(tmp_v, 6);

        /* Ensure only 4 MSB bits of mantissa are used as indexes */
        idx1_v = Q6_V_vand_VV(idx1_v, mask_idx1_v);

        idx1_v = Q6_Vb_vshuff_Vb(idx1_v);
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

        /* Convert inputs from hf vector to qf32 vector pair for Horner's method*/
        input_vp_qf32 = Q6_Wqf32_vmpy_Vqf16Vhf(sline2, one_v_hf);
        input_n_vp_qf32 = Q6_Wqf32_vmpy_VhfVhf(sline1, one_v_hf);

        /* Perform evaluation of polynomial using Horner's method */
        output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(Q6_V_lo_W(c3_coeff_vp), Q6_V_lo_W(input_vp_qf32));
        output_dv.V.lo = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(c2_coeff_vp));
        output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(input_vp_qf32));
        output_dv.V.lo = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(c1_coeff_vp));
        output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(input_vp_qf32));
        output_dv.V.lo = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(c0_coeff_vp));

        output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(Q6_V_hi_W(c3_coeff_vp), Q6_V_hi_W(input_vp_qf32));
        output_dv.V.hi = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(c2_coeff_vp));
        output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(input_vp_qf32));
        output_dv.V.hi = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(c1_coeff_vp));
        output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(input_vp_qf32));
        output_dv.V.hi = Q6_Vqf32_vadd_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(c0_coeff_vp));

        /* Multiply result by same normalization factor applied to input earlier */
        output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(norm_factor_qf32));
        output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(norm_factor_qf32));

        /* Calculate num * 1/den */
        output_dv.V.lo = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.lo, Q6_V_lo_W(input_n_vp_qf32));
        output_dv.V.hi = Q6_Vqf32_vmpy_Vqf32Vqf32(output_dv.V.hi, Q6_V_hi_W(input_n_vp_qf32));

        /* Convert from qf16 to hf */
        sout = Q6_Vhf_equals_Wqf32(output_dv.VV);

        /* Store output */
        vstu_variable(output_v_ptr, leftover_size, sout);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68  && __HVX_ARCH__ < 79 */
