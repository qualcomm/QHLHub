/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_conv1d_af.c

@brief
    Performs 1D convolution of a real float input signal with a real float
    kernel (no kernel flip, plain sliding-window dot product).

    Function prototype
        int32_t qhdsp_hvx_conv1d_af(const float *restrict input,
                                    const float *restrict kernel,
                                    float *restrict output,
                                    uint32_t n,
                                    uint32_t ksize)

    output[i] = sum(input[i+k] * kernel[k]) for k=0..ksize-1, i=0..n-1.
    Input array must contain at least n + ksize - 1 valid elements.

=============================================================================**/
#if __HVX_ARCH__ >= 68

#include "hvx_internal.h"

#ifndef VLEN
#define VLEN 128
#endif

#define QFLOATS_PER_VEC (VLEN/sizeof(float))

int32_t qhdsp_hvx_conv1d_af(const float *restrict input,
                            const float *restrict kernel,
                            float *restrict output,
                            uint32_t n,
                            uint32_t ksize)
{
    if ((input == NULL) || (kernel == NULL) || (output == NULL) ||
        ((uint32_t) input & (VLEN-1)) || ((uint32_t) kernel & (VLEN-1)) ||
        ((uint32_t) output & (VLEN-1)) || (n == 0) || (ksize == 0))
    {
        return -1;
    }

    uint32_t stride    = QFLOATS_PER_VEC;    /* 32 floats per vector */
    uint32_t vec_iters = n / (stride * 4);   /* 4x unroll */
    uint32_t tail_start = vec_iters * stride * 4;

    HVX_Vector vzero = Q6_V_vzero();

    /* Main loop: 4x unrolled. */
    for (uint32_t i = 0; i < vec_iters; i++)
    {
        uint32_t base = i * stride * 4;

        HVX_Vector acc0 = Q6_Vqf32_vadd_VsfVsf(vzero, vzero);
        HVX_Vector acc1 = Q6_Vqf32_vadd_VsfVsf(vzero, vzero);
        HVX_Vector acc2 = Q6_Vqf32_vadd_VsfVsf(vzero, vzero);
        HVX_Vector acc3 = Q6_Vqf32_vadd_VsfVsf(vzero, vzero);

        for (uint32_t k = 0; k < ksize; k++)
        {
            HVX_Vector vin0 = *(const HVX_UVector *)(input + base + 0*stride + k);
            HVX_Vector vin1 = *(const HVX_UVector *)(input + base + 1*stride + k);
            HVX_Vector vin2 = *(const HVX_UVector *)(input + base + 2*stride + k);
            HVX_Vector vin3 = *(const HVX_UVector *)(input + base + 3*stride + k);

            HVX_Vector vk = Q6_V_vsplat_R(*(const int *)(kernel + k));

            HVX_Vector prod0 = Q6_Vqf32_vmpy_VsfVsf(vin0, vk);
            HVX_Vector prod1 = Q6_Vqf32_vmpy_VsfVsf(vin1, vk);
            HVX_Vector prod2 = Q6_Vqf32_vmpy_VsfVsf(vin2, vk);
            HVX_Vector prod3 = Q6_Vqf32_vmpy_VsfVsf(vin3, vk);

            acc0 = Q6_Vqf32_vadd_Vqf32Vqf32(acc0, prod0);
            acc1 = Q6_Vqf32_vadd_Vqf32Vqf32(acc1, prod1);
            acc2 = Q6_Vqf32_vadd_Vqf32Vqf32(acc2, prod2);
            acc3 = Q6_Vqf32_vadd_Vqf32Vqf32(acc3, prod3);
        }

        HVX_Vector *dst = (HVX_Vector *)(output + base);
        dst[0] = Q6_Vsf_equals_Vqf32(acc0);
        dst[1] = Q6_Vsf_equals_Vqf32(acc1);
        dst[2] = Q6_Vsf_equals_Vqf32(acc2);
        dst[3] = Q6_Vsf_equals_Vqf32(acc3);
    }

    /* Tail: remaining elements. */
    while (tail_start < n)
    {
        uint32_t remaining = n - tail_start;
        uint32_t process = (remaining < stride) ? remaining : stride;

        HVX_Vector acc = Q6_Vqf32_vadd_VsfVsf(vzero, vzero);

        for (uint32_t k = 0; k < ksize; k++)
        {
            HVX_Vector vin = *(const HVX_UVector *)(input + tail_start + k);
            HVX_Vector vk  = Q6_V_vsplat_R(*(const int *)(kernel + k));
            HVX_Vector prod = Q6_Vqf32_vmpy_VsfVsf(vin, vk);
            acc = Q6_Vqf32_vadd_Vqf32Vqf32(acc, prod);
        }

        HVX_Vector result = Q6_Vsf_equals_Vqf32(acc);
        HVX_VectorPred pred = Q6_Q_vsetq2_R(process * (uint32_t)sizeof(float));
        Q6_vmem_QRIV(pred, (HVX_Vector *)(output + tail_start), result);

        tail_start += stride;
    }

    return 0;
}
#endif /* __HVX_ARCH__ >= 68 */
