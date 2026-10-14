/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_polyphase_fir_decim_af.c

@brief
    Polyphase FIR decimator for real float input, HVX vectorized across
    polyphase branch taps with a tree-reduction horizontal sum.

    Function prototype
        int32_t qhdsp_hvx_polyphase_fir_decim_af(const float *restrict input,
                                                  float *restrict output,
                                                  const float *restrict coeffs,
                                                  uint32_t input_len,
                                                  uint32_t M,
                                                  uint32_t P,
                                                  uint32_t N)

    output_len = input_len / M.
    output[out_idx] = sum_{p=0}^{P-1} sum_{n=0}^{N-1}
                           input[out_idx*M + p + n*M] * coeffs[p*N + n]
                       (skipping terms where the input index is out of range)

    For each output sample, and for each polyphase branch, the N taps are
    gathered (strided by M) into an aligned buffer and multiply-accumulated
    against the branch coefficients using HVX qf32 vector arithmetic; the
    per-vector partial sum is then horizontally reduced via a tree of
    rotate+add steps. The strided gather is inherently scalar (stride M is
    not expressible as a vector load), but all of the actual multiply and
    add arithmetic runs on HVX vectors.

=============================================================================**/
#if __HVX_ARCH__ >= 68

#include "hvx_internal.h"

#ifndef VLEN
#define VLEN 128
#endif

#define QFLOATS_PER_VEC (VLEN/sizeof(float))

static inline float hvx_horizontal_sum_qf32(HVX_Vector acc_qf, HVX_Vector zero_v)
{
    HVX_Vector acc_sf = Q6_Vsf_equals_Vqf32(acc_qf);
    HVX_Vector r16 = Q6_V_vror_VR(acc_sf, 64);
    HVX_Vector s16 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
        Q6_Vqf32_vadd_VsfVsf(acc_sf, zero_v), Q6_Vqf32_vadd_VsfVsf(r16, zero_v)));
    HVX_Vector r8 = Q6_V_vror_VR(s16, 32);
    HVX_Vector s8 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
        Q6_Vqf32_vadd_VsfVsf(s16, zero_v), Q6_Vqf32_vadd_VsfVsf(r8, zero_v)));
    HVX_Vector r4 = Q6_V_vror_VR(s8, 16);
    HVX_Vector s4 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
        Q6_Vqf32_vadd_VsfVsf(s8, zero_v), Q6_Vqf32_vadd_VsfVsf(r4, zero_v)));
    HVX_Vector r2 = Q6_V_vror_VR(s4, 8);
    HVX_Vector s2 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
        Q6_Vqf32_vadd_VsfVsf(s4, zero_v), Q6_Vqf32_vadd_VsfVsf(r2, zero_v)));
    HVX_Vector r1 = Q6_V_vror_VR(s2, 4);
    HVX_Vector s1 = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_Vqf32Vqf32(
        Q6_Vqf32_vadd_VsfVsf(s2, zero_v), Q6_Vqf32_vadd_VsfVsf(r1, zero_v)));

    union { HVX_Vector v; float f[QFLOATS_PER_VEC]; } u;
    u.v = s1;
    return u.f[0];
}

static float polyphase_branch_dot(const float *restrict input,
                                  uint32_t input_len,
                                  uint32_t input_idx,
                                  uint32_t M,
                                  const float *restrict branch_coeffs,
                                  uint32_t N,
                                  HVX_Vector zero_v,
                                  HVX_Vector zero_qf)
{
    uint32_t stride     = QFLOATS_PER_VEC;
    uint32_t vec_iters   = N / stride;
    uint32_t tail_taps   = N % stride;
    HVX_Vector acc_qf   = zero_qf;

    float gather_buf[QFLOATS_PER_VEC] __attribute__((aligned(VLEN)));

    for (uint32_t t = 0; t < vec_iters; t++)
    {
        uint32_t tap_base = t * stride;
        for (uint32_t i = 0; i < stride; i++)
        {
            uint32_t idx = input_idx + (tap_base + i) * M;
            gather_buf[i] = (idx < input_len) ? input[idx] : 0.0f;
        }

        HVX_Vector input_v = *(const HVX_Vector *)gather_buf;
        HVX_Vector coeff_v = *(const HVX_UVector *)(branch_coeffs + tap_base);
        HVX_Vector input_qf = Q6_Vqf32_vadd_VsfVsf(input_v, zero_v);
        HVX_Vector coeff_qf = Q6_Vqf32_vadd_VsfVsf(coeff_v, zero_v);
        acc_qf = Q6_Vqf32_vadd_Vqf32Vqf32(acc_qf, Q6_Vqf32_vmpy_Vqf32Vqf32(input_qf, coeff_qf));
    }

    if (tail_taps > 0)
    {
        float coeff_buf[QFLOATS_PER_VEC] __attribute__((aligned(VLEN)));
        uint32_t tap_base = vec_iters * stride;

        for (uint32_t i = 0; i < stride; i++)
        {
            if (i < tail_taps)
            {
                uint32_t idx = input_idx + (tap_base + i) * M;
                gather_buf[i] = (idx < input_len) ? input[idx] : 0.0f;
                coeff_buf[i]  = branch_coeffs[tap_base + i];
            }
            else
            {
                gather_buf[i] = 0.0f;
                coeff_buf[i]  = 0.0f;
            }
        }

        HVX_Vector input_v = *(const HVX_Vector *)gather_buf;
        HVX_Vector coeff_v = *(const HVX_Vector *)coeff_buf;
        HVX_Vector input_qf = Q6_Vqf32_vadd_VsfVsf(input_v, zero_v);
        HVX_Vector coeff_qf = Q6_Vqf32_vadd_VsfVsf(coeff_v, zero_v);
        acc_qf = Q6_Vqf32_vadd_Vqf32Vqf32(acc_qf, Q6_Vqf32_vmpy_Vqf32Vqf32(input_qf, coeff_qf));
    }

    return hvx_horizontal_sum_qf32(acc_qf, zero_v);
}

int32_t qhdsp_hvx_polyphase_fir_decim_af(const float *restrict input,
                                         float *restrict output,
                                         const float *restrict coeffs,
                                         uint32_t input_len,
                                         uint32_t M,
                                         uint32_t P,
                                         uint32_t N)
{
    if ((input == NULL) || (output == NULL) || (coeffs == NULL) ||
        ((uint32_t) input & (VLEN-1)) || ((uint32_t) output & (VLEN-1)) ||
        ((uint32_t) coeffs & (VLEN-1)) ||
        (input_len == 0) || (M == 0) || (P == 0) || (N == 0))
    {
        return -1;
    }

    uint32_t output_len = input_len / M;
    uint32_t stride       = QFLOATS_PER_VEC;

    HVX_Vector zero_v  = Q6_V_vzero();
    HVX_Vector zero_qf = Q6_Vqf32_vadd_VsfVsf(zero_v, zero_v);

    float out_buf[QFLOATS_PER_VEC] __attribute__((aligned(VLEN)));

    for (uint32_t block_start = 0; block_start < output_len; block_start += stride)
    {
        uint32_t block_len = ((output_len - block_start) < stride) ? (output_len - block_start) : stride;

        for (uint32_t lane = 0; lane < block_len; lane++)
        {
            uint32_t out_idx  = block_start + lane;
            uint32_t base_idx = out_idx * M;
            float acc = 0.0f;

            for (uint32_t p = 0; p < P; p++)
            {
                uint32_t input_idx = base_idx + p;
                if (input_idx < input_len)
                {
                    const float *branch_coeffs = coeffs + p * N;
                    acc += polyphase_branch_dot(input, input_len, input_idx, M,
                                                branch_coeffs, N, zero_v, zero_qf);
                }
            }

            out_buf[lane] = acc;
        }

        for (uint32_t lane = block_len; lane < stride; lane++)
        {
            out_buf[lane] = 0.0f;
        }

        if (block_len == stride)
        {
            *(HVX_Vector *)(output + block_start) = *(HVX_Vector *)out_buf;
        }
        else
        {
            HVX_VectorPred pred = Q6_Q_vsetq_R(block_len * (uint32_t)sizeof(float));
            Q6_vmem_QRIV(pred, (HVX_Vector *)(output + block_start), *(HVX_Vector *)out_buf);
        }
    }

    return 0;
}
#endif /* __HVX_ARCH__ >= 68 */
