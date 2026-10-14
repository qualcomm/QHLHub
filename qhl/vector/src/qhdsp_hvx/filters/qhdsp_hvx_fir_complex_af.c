/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_fir_complex_af.c

@brief
    Computes block FIR filtering of a complex float signal against a set
    of complex float taps.

    Function prototype
        int32_t qhdsp_hvx_fir_complex_af(const float *restrict input_re,
                                         const float *restrict input_im,
                                         const float *restrict taps_re,
                                         const float *restrict taps_im,
                                         float *restrict output_re,
                                         float *restrict output_im,
                                         uint32_t n,
                                         uint32_t num_taps)

    output[i] = sum(input[i+tap] * taps[tap]) for tap=0..num_taps-1, using
    complex multiplication (ac-bd) + (ad+bc)i.
    input_re/input_im must contain at least (n+num_taps-1) valid elements.

=============================================================================**/
#if __HVX_ARCH__ >= 68

#include "hvx_internal.h"

#ifndef VLEN
#define VLEN 128
#endif

#define QFLOATS_PER_VEC (VLEN/sizeof(float))

int32_t qhdsp_hvx_fir_complex_af(const float *restrict input_re,
                                 const float *restrict input_im,
                                 const float *restrict taps_re,
                                 const float *restrict taps_im,
                                 float *restrict output_re,
                                 float *restrict output_im,
                                 uint32_t n,
                                 uint32_t num_taps)
{
    if ((input_re == NULL) || (input_im == NULL) || (taps_re == NULL) ||
        (taps_im == NULL) || (output_re == NULL) || (output_im == NULL) ||
        ((uint32_t) input_re & (VLEN-1)) || ((uint32_t) input_im & (VLEN-1)) ||
        ((uint32_t) output_re & (VLEN-1)) || ((uint32_t) output_im & (VLEN-1)) ||
        (n == 0) || (num_taps == 0))
    {
        return -1;
    }

    uint32_t stride     = QFLOATS_PER_VEC;  /* 32 floats per vector */
    uint32_t vec_iters   = n / stride;
    uint32_t tail_elems  = n % stride;

    HVX_Vector zero_v = Q6_V_vzero();

    /* Process output samples in blocks of stride (one vector). */
    for (uint32_t out_idx = 0; out_idx < vec_iters; out_idx++)
    {
        HVX_Vector acc_re = Q6_Vqf32_vadd_VsfVsf(zero_v, zero_v);
        HVX_Vector acc_im = Q6_Vqf32_vadd_VsfVsf(zero_v, zero_v);

        for (uint32_t tap = 0; tap < num_taps; tap++)
        {
            const float *in_re_ptr = input_re + out_idx * stride + tap;
            const float *in_im_ptr = input_im + out_idx * stride + tap;

            HVX_Vector x_re = *(const HVX_UVector *)in_re_ptr;
            HVX_Vector x_im = *(const HVX_UVector *)in_im_ptr;

            HVX_Vector h_re = Q6_V_vsplat_R(*(const int *)(&taps_re[tap]));
            HVX_Vector h_im = Q6_V_vsplat_R(*(const int *)(&taps_im[tap]));

            HVX_Vector x_re_qf = Q6_Vqf32_vadd_VsfVsf(x_re, zero_v);
            HVX_Vector x_im_qf = Q6_Vqf32_vadd_VsfVsf(x_im, zero_v);
            HVX_Vector h_re_qf = Q6_Vqf32_vadd_VsfVsf(h_re, zero_v);
            HVX_Vector h_im_qf = Q6_Vqf32_vadd_VsfVsf(h_im, zero_v);

            /* Complex multiply: (x_re + i*x_im) * (h_re + i*h_im)
             *   real = x_re*h_re - x_im*h_im
             *   imag = x_re*h_im + x_im*h_re
             */
            HVX_Vector prod_rr = Q6_Vqf32_vmpy_Vqf32Vqf32(x_re_qf, h_re_qf);
            HVX_Vector prod_ii = Q6_Vqf32_vmpy_Vqf32Vqf32(x_im_qf, h_im_qf);
            HVX_Vector prod_ri = Q6_Vqf32_vmpy_Vqf32Vqf32(x_re_qf, h_im_qf);
            HVX_Vector prod_ir = Q6_Vqf32_vmpy_Vqf32Vqf32(x_im_qf, h_re_qf);

            HVX_Vector out_re_tap = Q6_Vqf32_vsub_Vqf32Vqf32(prod_rr, prod_ii);
            HVX_Vector out_im_tap = Q6_Vqf32_vadd_Vqf32Vqf32(prod_ri, prod_ir);

            acc_re = Q6_Vqf32_vadd_Vqf32Vqf32(acc_re, out_re_tap);
            acc_im = Q6_Vqf32_vadd_Vqf32Vqf32(acc_im, out_im_tap);
        }

        HVX_Vector result_re = Q6_Vsf_equals_Vqf32(acc_re);
        HVX_Vector result_im = Q6_Vsf_equals_Vqf32(acc_im);

        *(HVX_Vector *)(output_re + out_idx * stride) = result_re;
        *(HVX_Vector *)(output_im + out_idx * stride) = result_im;
    }

    /* Tail: remaining output samples using predicated stores. */
    if (tail_elems > 0)
    {
        uint32_t tail_bytes = tail_elems * (uint32_t)sizeof(float);
        HVX_VectorPred pred = Q6_Q_vsetq_R(tail_bytes);

        HVX_Vector acc_re = Q6_Vqf32_vadd_VsfVsf(zero_v, zero_v);
        HVX_Vector acc_im = Q6_Vqf32_vadd_VsfVsf(zero_v, zero_v);

        for (uint32_t tap = 0; tap < num_taps; tap++)
        {
            const float *in_re_ptr = input_re + vec_iters * stride + tap;
            const float *in_im_ptr = input_im + vec_iters * stride + tap;

            HVX_Vector x_re = *(const HVX_UVector *)in_re_ptr;
            HVX_Vector x_im = *(const HVX_UVector *)in_im_ptr;

            HVX_Vector h_re = Q6_V_vsplat_R(*(const int *)(&taps_re[tap]));
            HVX_Vector h_im = Q6_V_vsplat_R(*(const int *)(&taps_im[tap]));

            HVX_Vector x_re_qf = Q6_Vqf32_vadd_VsfVsf(x_re, zero_v);
            HVX_Vector x_im_qf = Q6_Vqf32_vadd_VsfVsf(x_im, zero_v);
            HVX_Vector h_re_qf = Q6_Vqf32_vadd_VsfVsf(h_re, zero_v);
            HVX_Vector h_im_qf = Q6_Vqf32_vadd_VsfVsf(h_im, zero_v);

            HVX_Vector prod_rr = Q6_Vqf32_vmpy_Vqf32Vqf32(x_re_qf, h_re_qf);
            HVX_Vector prod_ii = Q6_Vqf32_vmpy_Vqf32Vqf32(x_im_qf, h_im_qf);
            HVX_Vector prod_ri = Q6_Vqf32_vmpy_Vqf32Vqf32(x_re_qf, h_im_qf);
            HVX_Vector prod_ir = Q6_Vqf32_vmpy_Vqf32Vqf32(x_im_qf, h_re_qf);

            HVX_Vector out_re_tap = Q6_Vqf32_vsub_Vqf32Vqf32(prod_rr, prod_ii);
            HVX_Vector out_im_tap = Q6_Vqf32_vadd_Vqf32Vqf32(prod_ri, prod_ir);

            acc_re = Q6_Vqf32_vadd_Vqf32Vqf32(acc_re, out_re_tap);
            acc_im = Q6_Vqf32_vadd_Vqf32Vqf32(acc_im, out_im_tap);
        }

        HVX_Vector result_re = Q6_Vsf_equals_Vqf32(acc_re);
        HVX_Vector result_im = Q6_Vsf_equals_Vqf32(acc_im);

        Q6_vmem_QRIV(pred, (HVX_Vector *)(output_re + vec_iters * stride), result_re);
        Q6_vmem_QRIV(pred, (HVX_Vector *)(output_im + vec_iters * stride), result_im);
    }

    return 0;
}
#endif /* __HVX_ARCH__ >= 68 */
