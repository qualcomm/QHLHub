/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_polyphase_fir_decim_complex_af.c

@brief
    Polyphase FIR decimator for complex-interleaved float input, HVX
    vectorized across independent output samples.

    Function prototype
        int32_t qhdsp_hvx_polyphase_fir_decim_complex_af(const float *restrict input,
                                                          float *restrict output,
                                                          const float *restrict coeffs,
                                                          uint32_t input_len,
                                                          uint32_t M,
                                                          uint32_t n_taps)

    input is a complex-interleaved buffer of input_len complex samples
    (2*input_len floats). coeffs holds n_taps real coefficients. L = n_taps/M
    taps per polyphase branch. output holds n_output = input_len/M complex
    samples (2*n_output floats).

    output[k] = sum_{phase=0}^{M-1} sum_{l=0}^{L-1}
                    coeffs[phase + l*M] * input[k*M + phase + l]
                (skipping terms where k*M+phase+l >= input_len)

    Vectorization strategy: 32 consecutive output samples (one per HVX vector
    lane) are computed in parallel. For each (phase, l) branch/tap pair, the
    corresponding strided input samples for all 32 output lanes are gathered
    (bounds-checked) into an aligned buffer and then multiply-accumulated
    with the (scalar, lane-broadcast) coefficient using genuine HVX qf32
    vector arithmetic. The gather step is scalar because the per-lane input
    offset is not affine in the lane index for a general M; this matches the
    precedent set by the upstream reference vectorized polyphase decimator.

=============================================================================**/
#if __HVX_ARCH__ >= 68

#include "hvx_internal.h"

#ifndef VLEN
#define VLEN 128
#endif

#define QFLOATS_PER_VEC (VLEN/sizeof(float))

int32_t qhdsp_hvx_polyphase_fir_decim_complex_af(const float *restrict input,
                                                 float *restrict output,
                                                 const float *restrict coeffs,
                                                 uint32_t input_len,
                                                 uint32_t M,
                                                 uint32_t n_taps)
{
    if ((input == NULL) || (output == NULL) || (coeffs == NULL) ||
        ((uint32_t) input & (VLEN-1)) || ((uint32_t) output & (VLEN-1)) ||
        ((uint32_t) coeffs & (VLEN-1)) ||
        (input_len == 0) || (M == 0) || (n_taps == 0) || (n_taps < M))
    {
        return -1;
    }

    uint32_t stride    = QFLOATS_PER_VEC;   /* 32 output samples per block */
    uint32_t L          = n_taps / M;        /* taps per polyphase branch  */
    uint32_t n_output    = input_len / M;

    if (n_output == 0)
    {
        return 0;
    }

    HVX_Vector zero_v  = Q6_V_vzero();
    HVX_Vector zero_qf = Q6_Vqf32_vadd_VsfVsf(zero_v, zero_v);

    float gather_re[QFLOATS_PER_VEC] __attribute__((aligned(VLEN)));
    float gather_im[QFLOATS_PER_VEC] __attribute__((aligned(VLEN)));
    float out_re[QFLOATS_PER_VEC] __attribute__((aligned(VLEN)));
    float out_im[QFLOATS_PER_VEC] __attribute__((aligned(VLEN)));

    for (uint32_t block_start = 0; block_start < n_output; block_start += stride)
    {
        uint32_t block_len = ((n_output - block_start) < stride) ? (n_output - block_start) : stride;

        HVX_Vector acc_re_qf = zero_qf;
        HVX_Vector acc_im_qf = zero_qf;

        for (uint32_t phase = 0; phase < M; phase++)
        {
            for (uint32_t l = 0; l < L; l++)
            {
                float coeff = coeffs[phase + l * M];
                HVX_Vector coeff_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&coeff), zero_v);

                for (uint32_t lane = 0; lane < stride; lane++)
                {
                    if (lane < block_len)
                    {
                        uint32_t k = block_start + lane;
                        uint32_t input_idx = k * M + phase + l;
                        if (input_idx < input_len)
                        {
                            gather_re[lane] = input[2 * input_idx];
                            gather_im[lane] = input[2 * input_idx + 1];
                        }
                        else
                        {
                            gather_re[lane] = 0.0f;
                            gather_im[lane] = 0.0f;
                        }
                    }
                    else
                    {
                        gather_re[lane] = 0.0f;
                        gather_im[lane] = 0.0f;
                    }
                }

                HVX_Vector re_v = *(const HVX_Vector *)gather_re;
                HVX_Vector im_v = *(const HVX_Vector *)gather_im;
                HVX_Vector re_qf = Q6_Vqf32_vadd_VsfVsf(re_v, zero_v);
                HVX_Vector im_qf = Q6_Vqf32_vadd_VsfVsf(im_v, zero_v);

                acc_re_qf = Q6_Vqf32_vadd_Vqf32Vqf32(acc_re_qf, Q6_Vqf32_vmpy_Vqf32Vqf32(coeff_qf, re_qf));
                acc_im_qf = Q6_Vqf32_vadd_Vqf32Vqf32(acc_im_qf, Q6_Vqf32_vmpy_Vqf32Vqf32(coeff_qf, im_qf));
            }
        }

        *(HVX_Vector *)out_re = Q6_Vsf_equals_Vqf32(acc_re_qf);
        *(HVX_Vector *)out_im = Q6_Vsf_equals_Vqf32(acc_im_qf);

        for (uint32_t lane = 0; lane < block_len; lane++)
        {
            output[2 * (block_start + lane)]     = out_re[lane];
            output[2 * (block_start + lane) + 1] = out_im[lane];
        }
    }

    return 0;
}
#endif /* __HVX_ARCH__ >= 68 */
