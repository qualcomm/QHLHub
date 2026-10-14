/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhcomplex_hvx_cexp_acf.c

@brief
    HVX function that computes the complex base-e exponential over the
    elements of an input array of float complex values.

    Function prototype
        int32_t qhcomplex_hvx_cexp_acf(float complex *restrict input,
                                        float complex *restrict output,
                                        uint32_t size)

    Reference C code

       See qhcomplex_cexp_f.S

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>

#include "qhcomplex_hvx.h"
#include <hexagon_types.h>
#include <hexagon_protos.h>

#define VLEN 128

/* Polynomial approximation of exp(x), clamped to [-87, 87] to avoid overflow. */
static inline HVX_Vector hvx_exp_approx(HVX_Vector x)
{
    HVX_Vector zero = Q6_V_vzero();

    HVX_Vector max_val = Q6_V_vsplat_R(0x42AE0000);  /* 87.0f */
    HVX_Vector min_val = Q6_V_vsplat_R(0xC2AE0000);  /* -87.0f */

    HVX_VectorPred q_max = Q6_Q_vcmp_gt_VsfVsf(x, max_val);
    HVX_VectorPred q_min = Q6_Q_vcmp_gt_VsfVsf(min_val, x);
    x = Q6_V_vmux_QVV(q_max, max_val, x);
    x = Q6_V_vmux_QVV(q_min, min_val, x);

    /* exp(x) ~= 1 + x + x^2/2 + x^3/6 + x^4/24 + x^5/120, evaluated via Horner's method. */
    HVX_Vector c5 = Q6_V_vsplat_R(0x3C088889);  /* 1/120 */
    HVX_Vector c4 = Q6_V_vsplat_R(0x3D2AAAAB);  /* 1/24 */
    HVX_Vector c3 = Q6_V_vsplat_R(0x3E2AAAAB);  /* 1/6 */
    HVX_Vector c2 = Q6_V_vsplat_R(0x3F000000);  /* 1/2 */
    HVX_Vector c1 = Q6_V_vsplat_R(0x3F800000);  /* 1.0 */
    HVX_Vector c0 = Q6_V_vsplat_R(0x3F800000);  /* 1.0 */

    HVX_Vector x_qf32 = Q6_Vqf32_vadd_VsfVsf(x, zero);
    HVX_Vector c5_qf32 = Q6_Vqf32_vadd_VsfVsf(c5, zero);
    HVX_Vector c4_qf32 = Q6_Vqf32_vadd_VsfVsf(c4, zero);
    HVX_Vector c3_qf32 = Q6_Vqf32_vadd_VsfVsf(c3, zero);
    HVX_Vector c2_qf32 = Q6_Vqf32_vadd_VsfVsf(c2, zero);
    HVX_Vector c1_qf32 = Q6_Vqf32_vadd_VsfVsf(c1, zero);
    HVX_Vector c0_qf32 = Q6_Vqf32_vadd_VsfVsf(c0, zero);

    HVX_Vector result = c5_qf32;
    result = Q6_Vqf32_vmpy_Vqf32Vqf32(result, x_qf32);
    result = Q6_Vqf32_vadd_Vqf32Vqf32(result, c4_qf32);
    result = Q6_Vqf32_vmpy_Vqf32Vqf32(result, x_qf32);
    result = Q6_Vqf32_vadd_Vqf32Vqf32(result, c3_qf32);
    result = Q6_Vqf32_vmpy_Vqf32Vqf32(result, x_qf32);
    result = Q6_Vqf32_vadd_Vqf32Vqf32(result, c2_qf32);
    result = Q6_Vqf32_vmpy_Vqf32Vqf32(result, x_qf32);
    result = Q6_Vqf32_vadd_Vqf32Vqf32(result, c1_qf32);
    result = Q6_Vqf32_vmpy_Vqf32Vqf32(result, x_qf32);
    result = Q6_Vqf32_vadd_Vqf32Vqf32(result, c0_qf32);

    return Q6_Vsf_equals_Vqf32(result);
}

/* Polynomial approximation of sin(x), valid over range [-pi, pi]. */
static inline HVX_Vector hvx_sin_approx(HVX_Vector x)
{
    HVX_Vector zero = Q6_V_vzero();

    /* sin(x) ~= x - x^3/6 + x^5/120 */
    HVX_Vector c5 = Q6_V_vsplat_R(0x3C088889);  /* 1/120 */
    HVX_Vector c3 = Q6_V_vsplat_R(0xBE2AAAAB);  /* -1/6 */
    HVX_Vector one = Q6_V_vsplat_R(0x3F800000);

    HVX_Vector x_qf32 = Q6_Vqf32_vadd_VsfVsf(x, zero);
    HVX_Vector x2 = Q6_Vqf32_vmpy_VsfVsf(x, x);
    HVX_Vector c5_qf32 = Q6_Vqf32_vadd_VsfVsf(c5, zero);
    HVX_Vector c3_qf32 = Q6_Vqf32_vadd_VsfVsf(c3, zero);
    HVX_Vector one_qf32 = Q6_Vqf32_vadd_VsfVsf(one, zero);

    HVX_Vector result = Q6_Vqf32_vmpy_Vqf32Vqf32(c5_qf32, x2);
    result = Q6_Vqf32_vadd_Vqf32Vqf32(result, c3_qf32);
    result = Q6_Vqf32_vmpy_Vqf32Vqf32(result, x2);
    result = Q6_Vqf32_vadd_Vqf32Vqf32(result, one_qf32);
    result = Q6_Vqf32_vmpy_Vqf32Vqf32(result, x_qf32);

    return Q6_Vsf_equals_Vqf32(result);
}

/* Polynomial approximation of cos(x), valid over range [-pi, pi]. */
static inline HVX_Vector hvx_cos_approx(HVX_Vector x)
{
    HVX_Vector zero = Q6_V_vzero();

    /* cos(x) ~= 1 - x^2/2 + x^4/24 */
    HVX_Vector c4 = Q6_V_vsplat_R(0x3D2AAAAB);  /* 1/24 */
    HVX_Vector c2 = Q6_V_vsplat_R(0xBF000000);  /* -1/2 */
    HVX_Vector one = Q6_V_vsplat_R(0x3F800000);

    HVX_Vector x2 = Q6_Vqf32_vmpy_VsfVsf(x, x);
    HVX_Vector c4_qf32 = Q6_Vqf32_vadd_VsfVsf(c4, zero);
    HVX_Vector c2_qf32 = Q6_Vqf32_vadd_VsfVsf(c2, zero);
    HVX_Vector one_qf32 = Q6_Vqf32_vadd_VsfVsf(one, zero);

    HVX_Vector result = Q6_Vqf32_vmpy_Vqf32Vqf32(c4_qf32, x2);
    result = Q6_Vqf32_vadd_Vqf32Vqf32(result, c2_qf32);
    result = Q6_Vqf32_vmpy_Vqf32Vqf32(result, x2);
    result = Q6_Vqf32_vadd_Vqf32Vqf32(result, one_qf32);

    return Q6_Vsf_equals_Vqf32(result);
}

int32_t qhcomplex_hvx_cexp_acf(float complex *restrict input, float complex *restrict output, uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    int stride = VLEN / (int)sizeof(float complex);  /* 16 complex per vector */
    int vec_iters = (int)size / stride;
    int tail_elems = (int)size % stride;

    const HVX_Vector *src = (const HVX_Vector *)input;
          HVX_Vector *dst = (HVX_Vector *)output;

    /* Main vectorized loop - process 16 complex numbers per iteration. */
    for (int i = 0; i < vec_iters; i++)
    {
        HVX_Vector v = *src++;

        /* Deinterleave real and imaginary parts using vdeal. */
        HVX_VectorPair deinterleaved = Q6_W_vdeal_VVR(v, v, -4);
        HVX_Vector real = Q6_V_lo_W(deinterleaved);
        HVX_Vector imag = Q6_V_hi_W(deinterleaved);

        HVX_Vector exp_a = hvx_exp_approx(real);
        HVX_Vector sin_b = hvx_sin_approx(imag);
        HVX_Vector cos_b = hvx_cos_approx(imag);

        /* real_out = exp_a * cos_b, imag_out = exp_a * sin_b */
        HVX_Vector real_out = Q6_Vqf32_vmpy_VsfVsf(exp_a, cos_b);
        HVX_Vector imag_out = Q6_Vqf32_vmpy_VsfVsf(exp_a, sin_b);

        real_out = Q6_Vsf_equals_Vqf32(real_out);
        imag_out = Q6_Vsf_equals_Vqf32(imag_out);

        /* Interleave real and imaginary parts back using vshuff. */
        HVX_VectorPair interleaved = Q6_W_vshuff_VVR(imag_out, real_out, -4);
        HVX_Vector result = Q6_V_lo_W(interleaved);

        *dst++ = result;
    }

    /* Tail: remaining elements, handled with a predicated store. */
    if (tail_elems > 0)
    {
        int tail_bytes = tail_elems * (int)sizeof(float complex);
        HVX_VectorPred pred = Q6_Q_vsetq2_R(tail_bytes);

        HVX_Vector tail_v = *src;

        HVX_VectorPair deinterleaved = Q6_W_vdeal_VVR(tail_v, tail_v, -4);
        HVX_Vector real = Q6_V_lo_W(deinterleaved);
        HVX_Vector imag = Q6_V_hi_W(deinterleaved);

        HVX_Vector exp_a = hvx_exp_approx(real);
        HVX_Vector sin_b = hvx_sin_approx(imag);
        HVX_Vector cos_b = hvx_cos_approx(imag);

        HVX_Vector real_out = Q6_Vqf32_vmpy_VsfVsf(exp_a, cos_b);
        HVX_Vector imag_out = Q6_Vqf32_vmpy_VsfVsf(exp_a, sin_b);

        real_out = Q6_Vsf_equals_Vqf32(real_out);
        imag_out = Q6_Vsf_equals_Vqf32(imag_out);

        HVX_VectorPair interleaved = Q6_W_vshuff_VVR(imag_out, real_out, -4);
        HVX_Vector tail_r = Q6_V_lo_W(interleaved);

        Q6_vmem_QRIV(pred, dst, tail_r);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
