/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_iir_biquad_af.c

@brief
    Second-order IIR biquad filter (Direct Form II Transposed) with an
    HVX-accelerated feedforward (FIR) stage.

    Function prototype
        int32_t qhdsp_hvx_iir_biquad_af(const float *restrict input,
                                        float *restrict output,
                                        uint32_t n,
                                        float b0, float b1, float b2,
                                        float a1, float a2,
                                        float *restrict state)

    y[n] = b0*x[n] + b1*x[n-1] + b2*x[n-2] - a1*y[n-1] - a2*y[n-2]

    The feedforward terms are computed a vector-block at a time using HVX;
    the feedback recurrence is inherently sequential and is applied per
    block right after its feedforward terms are ready.
    state = [x[n-1], x[n-2], y[n-1], y[n-2]].

=============================================================================**/
#if __HVX_ARCH__ >= 68

#include "hvx_internal.h"

#ifndef VLEN
#define VLEN 128
#endif

#define QFLOATS_PER_VEC (VLEN/sizeof(float))

int32_t qhdsp_hvx_iir_biquad_af(const float *restrict input,
                                float *restrict output,
                                uint32_t n,
                                float b0, float b1, float b2,
                                float a1, float a2,
                                float *restrict state)
{
    if ((input == NULL) || (output == NULL) || (state == NULL) ||
        ((uint32_t) input & (VLEN-1)) || ((uint32_t) output & (VLEN-1)) ||
        (n == 0))
    {
        return -1;
    }

    uint32_t stride = QFLOATS_PER_VEC;  /* 32 floats per vector */

    float xn1 = state[0];
    float xn2 = state[1];
    float yn1 = state[2];
    float yn2 = state[3];

    HVX_Vector zero_v = Q6_V_vzero();
    HVX_Vector b0_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&b0), zero_v);
    HVX_Vector b1_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&b1), zero_v);
    HVX_Vector b2_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&b2), zero_v);

    float fir_block[QFLOATS_PER_VEC] __attribute__((aligned(VLEN)));

    /* Scalar prologue: the first two samples need x[-1]/x[-2] from state,
     * which cannot be expressed as a contiguous unaligned load from input. */
    uint32_t scalar_prologue = (n < 2) ? n : 2;
    for (uint32_t i = 0; i < scalar_prologue; i++)
    {
        float xn = input[i];
        float fir = b0 * xn + b1 * xn1 + b2 * xn2;
        float yn  = fir - a1 * yn1 - a2 * yn2;
        output[i] = yn;
        xn2 = xn1; xn1 = xn;
        yn2 = yn1; yn1 = yn;
    }

    /* From here on, x[n-1]/x[n-2] are always in-bounds elements of input[]. */
    for (uint32_t block_start = scalar_prologue; block_start < n; block_start += stride)
    {
        uint32_t block_len = ((n - block_start) < stride) ? (n - block_start) : stride;

        HVX_Vector xn_v  = *(const HVX_UVector *)(input + block_start);
        HVX_Vector xn1_v = *(const HVX_UVector *)(input + block_start - 1);
        HVX_Vector xn2_v = *(const HVX_UVector *)(input + block_start - 2);

        HVX_Vector xn_qf  = Q6_Vqf32_vadd_VsfVsf(xn_v, zero_v);
        HVX_Vector xn1_qf = Q6_Vqf32_vadd_VsfVsf(xn1_v, zero_v);
        HVX_Vector xn2_qf = Q6_Vqf32_vadd_VsfVsf(xn2_v, zero_v);

        HVX_Vector t0 = Q6_Vqf32_vmpy_Vqf32Vqf32(b0_qf, xn_qf);
        HVX_Vector t1 = Q6_Vqf32_vmpy_Vqf32Vqf32(b1_qf, xn1_qf);
        HVX_Vector t2 = Q6_Vqf32_vmpy_Vqf32Vqf32(b2_qf, xn2_qf);

        HVX_Vector fir = Q6_Vqf32_vadd_Vqf32Vqf32(t0, t1);
        fir = Q6_Vqf32_vadd_Vqf32Vqf32(fir, t2);

        HVX_Vector fir_sf = Q6_Vsf_equals_Vqf32(fir);
        *(HVX_Vector *)fir_block = fir_sf;

        /* Sequential IIR feedback for this block (data-dependent, cannot vectorize). */
        for (uint32_t j = 0; j < block_len; j++)
        {
            float yn = fir_block[j] - a1 * yn1 - a2 * yn2;
            output[block_start + j] = yn;
            yn2 = yn1;
            yn1 = yn;
        }
    }

    if (n >= 2)
    {
        xn1 = input[n - 1];
        xn2 = input[n - 2];
    }
    else
    {
        xn2 = xn1;
        xn1 = input[0];
    }

    state[0] = xn1;
    state[1] = xn2;
    state[2] = yn1;
    state[3] = yn2;

    return 0;
}
#endif /* __HVX_ARCH__ >= 68 */
