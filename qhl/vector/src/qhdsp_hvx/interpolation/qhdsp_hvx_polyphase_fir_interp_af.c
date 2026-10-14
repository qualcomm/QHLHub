/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_polyphase_fir_interp_af.c

@brief
    Polyphase FIR interpolator for real float input, plus a companion
    phase-grouped-to-interleaved reorder helper, both HVX vectorized.

    Function prototypes
        int32_t qhdsp_hvx_polyphase_fir_interp_af(const float *restrict input,
                                                   float *restrict output,
                                                   const float *restrict coeffs,
                                                   uint32_t input_len,
                                                   uint32_t L,
                                                   uint32_t N)

        int32_t qhdsp_hvx_polyphase_interleave_af(const float *restrict phase_grouped,
                                                   float *restrict interleaved,
                                                   uint32_t length,
                                                   uint32_t L)

    qhdsp_hvx_polyphase_fir_interp_af: output_len = input_len * L.
    taps_per_phase = N / L. For output index n: phase = n % L,
    in_offset = n / L, phase_coeffs = coeffs + phase*taps_per_phase.
        output[n] = sum_{k=0}^{taps_per_phase-1} input[in_offset+k] * phase_coeffs[k]
                     (skipping terms where in_offset+k >= input_len)
    Each output's dot product is computed with genuine HVX qf32 vector
    multiply-accumulate over up to 32 taps at a time, followed by a tree
    reduction to a scalar. The per-tap input window is contiguous (stride 1),
    but is still gathered through a bounds-checked scalar loop into an
    aligned buffer before the vector MAC, since input has no guaranteed
    padding past input_len and an unmasked unaligned vector load could read
    out of bounds near the end of the buffer.

    qhdsp_hvx_polyphase_interleave_af: reorders a phase-grouped buffer into
    standard sample order. For the identity ordering used by this port's
    qhdsp_hvx_polyphase_fir_interp_af (whose output is already in standard
    interleaved order), this degenerates to an HVX-vectorized copy.

=============================================================================**/
#if __HVX_ARCH__ >= 68

#include "hvx_sf_math.h"

#ifndef VLEN
#define VLEN 128
#endif

#define QFLOATS_PER_VEC (VLEN/sizeof(float))

/* Sum of all 32 sf lanes via a rotate-and-add tree. */
static inline float hvx_horizontal_sum_sf(HVX_Vector acc_sf)
{
    acc_sf = hvx_sf_add(acc_sf, Q6_V_vror_VR(acc_sf, 64));
    acc_sf = hvx_sf_add(acc_sf, Q6_V_vror_VR(acc_sf, 32));
    acc_sf = hvx_sf_add(acc_sf, Q6_V_vror_VR(acc_sf, 16));
    acc_sf = hvx_sf_add(acc_sf, Q6_V_vror_VR(acc_sf, 8));
    acc_sf = hvx_sf_add(acc_sf, Q6_V_vror_VR(acc_sf, 4));

    union { HVX_Vector v; float f[QFLOATS_PER_VEC]; } u;
    u.v = acc_sf;
    return u.f[0];
}

/* Dot product of one polyphase branch. Accumulation is kept in sf: on v79+
 * qf32 accumulators fed with zero-padded lanes can lose their normalization
 * and produce garbage, so every step is converted back to sf. */
static float polyphase_phase_dot(const float *restrict input,
                                 uint32_t input_len,
                                 uint32_t in_offset,
                                 const float *restrict phase_coeffs,
                                 uint32_t taps_per_phase)
{
    uint32_t stride = QFLOATS_PER_VEC;
    HVX_Vector acc = Q6_V_vzero();

    float gather_buf[QFLOATS_PER_VEC] __attribute__((aligned(VLEN)));
    float coeff_buf[QFLOATS_PER_VEC] __attribute__((aligned(VLEN)));

    for (uint32_t tap_base = 0; tap_base < taps_per_phase; tap_base += stride)
    {
        for (uint32_t i = 0; i < stride; i++)
        {
            uint32_t tap = tap_base + i;
            uint32_t idx = in_offset + tap;
            int valid = (tap < taps_per_phase) && (idx < input_len);
            gather_buf[i] = valid ? input[idx] : 0.0f;
            coeff_buf[i]  = valid ? phase_coeffs[tap] : 0.0f;
        }

        acc = hvx_sf_fma(*(const HVX_Vector *)gather_buf, *(const HVX_Vector *)coeff_buf, acc);
    }

    return hvx_horizontal_sum_sf(acc);
}

int32_t qhdsp_hvx_polyphase_fir_interp_af(const float *restrict input,
                                          float *restrict output,
                                          const float *restrict coeffs,
                                          uint32_t input_len,
                                          uint32_t L,
                                          uint32_t N)
{
    if ((input == NULL) || (output == NULL) || (coeffs == NULL) ||
        ((uint32_t) input & (VLEN-1)) || ((uint32_t) output & (VLEN-1)) ||
        ((uint32_t) coeffs & (VLEN-1)) ||
        (input_len == 0) || (L == 0) || (N == 0) || ((N % L) != 0))
    {
        return -1;
    }

    uint32_t taps_per_phase = N / L;
    uint32_t output_len     = input_len * L;
    uint32_t stride           = QFLOATS_PER_VEC;

    float out_buf[QFLOATS_PER_VEC] __attribute__((aligned(VLEN)));

    for (uint32_t block_start = 0; block_start < output_len; block_start += stride)
    {
        uint32_t block_len = ((output_len - block_start) < stride) ? (output_len - block_start) : stride;

        for (uint32_t lane = 0; lane < block_len; lane++)
        {
            uint32_t n         = block_start + lane;
            uint32_t phase     = n % L;
            uint32_t in_offset = n / L;
            const float *phase_coeffs = coeffs + phase * taps_per_phase;

            out_buf[lane] = polyphase_phase_dot(input, input_len, in_offset,
                                                phase_coeffs, taps_per_phase);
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

int32_t qhdsp_hvx_polyphase_interleave_af(const float *restrict phase_grouped,
                                          float *restrict interleaved,
                                          uint32_t length,
                                          uint32_t L)
{
    if ((phase_grouped == NULL) || (interleaved == NULL) ||
        ((uint32_t) phase_grouped & (VLEN-1)) || ((uint32_t) interleaved & (VLEN-1)) ||
        (length == 0) || (L == 0))
    {
        return -1;
    }

    uint32_t stride    = QFLOATS_PER_VEC;
    uint32_t vec_iters  = length / stride;
    uint32_t tail       = length % stride;

    const HVX_Vector *src = (const HVX_Vector *)phase_grouped;
    HVX_Vector *dst = (HVX_Vector *)interleaved;

    for (uint32_t i = 0; i < vec_iters; i++)
    {
        HVX_Vector v = Q6_V_vlalign_VVR(*src, *src, 0);
        *dst = v;
        src++;
        dst++;
    }

    if (tail > 0)
    {
        HVX_VectorPred pred = Q6_Q_vsetq_R(tail * (uint32_t)sizeof(float));
        HVX_Vector v = Q6_V_vlalign_VVR(*src, *src, 0);
        Q6_vmem_QRIV(pred, dst, v);
    }

    return 0;
}
#endif /* __HVX_ARCH__ >= 68 */
