/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_iir_biquad_complex_af.c

@brief
    Second-order complex IIR biquad filter (Direct Form II Transposed)
    processing 16 independent complex channels in parallel, one channel per
    HVX vector lane.

    Function prototype
        int32_t qhdsp_hvx_iir_biquad_complex_af(const float *restrict input,
                                                 float *restrict output,
                                                 uint32_t n,
                                                 float b0_r, float b0_i,
                                                 float b1_r, float b1_i,
                                                 float b2_r, float b2_i,
                                                 float a1_r, float a1_i,
                                                 float a2_r, float a2_i,
                                                 float *restrict state)

    y[n]  = b0*x[n] + w1[n-1]
    w1[n] = b1*x[n] - a1*y[n] + w2[n-1]
    w2[n] = b2*x[n] - a2*y[n]
    (complex arithmetic; b/a coefficients are shared across all 16 channels)

    input/output layout per time step: 16 interleaved complex samples
    (32 floats: ch0_r, ch0_i, ch1_r, ch1_i, ..., ch15_r, ch15_i), n time steps.
    state layout: [w1 for 16 channels interleaved (32 floats),
                   w2 for 16 channels interleaved (32 floats)] = 64 floats.

    IIR filters have sample-to-sample dependencies within a channel, so the
    time loop is sequential; vectorization instead comes from processing all
    16 channels simultaneously within each iteration.

=============================================================================**/
#if __HVX_ARCH__ >= 68

#include "hvx_internal.h"

#ifndef VLEN
#define VLEN 128
#endif

#define QFLOATS_PER_VEC (VLEN/sizeof(float))
#define NUM_CHANNELS    16

/* Complex multiply: (ar + j*ai) * (br + j*bi) = (ar*br - ai*bi) + j*(ar*bi + ai*br) */
static inline void complex_mult_qf32(HVX_Vector ar_qf, HVX_Vector ai_qf,
                                      HVX_Vector br_qf, HVX_Vector bi_qf,
                                      HVX_Vector *out_r_qf, HVX_Vector *out_i_qf)
{
    HVX_Vector t1 = Q6_Vqf32_vmpy_Vqf32Vqf32(ar_qf, br_qf);
    HVX_Vector t2 = Q6_Vqf32_vmpy_Vqf32Vqf32(ai_qf, bi_qf);
    HVX_Vector t3 = Q6_Vqf32_vmpy_Vqf32Vqf32(ar_qf, bi_qf);
    HVX_Vector t4 = Q6_Vqf32_vmpy_Vqf32Vqf32(ai_qf, br_qf);

    *out_r_qf = Q6_Vqf32_vsub_Vqf32Vqf32(t1, t2);
    *out_i_qf = Q6_Vqf32_vadd_Vqf32Vqf32(t3, t4);
}

int32_t qhdsp_hvx_iir_biquad_complex_af(const float *restrict input,
                                        float *restrict output,
                                        uint32_t n,
                                        float b0_r, float b0_i,
                                        float b1_r, float b1_i,
                                        float b2_r, float b2_i,
                                        float a1_r, float a1_i,
                                        float a2_r, float a2_i,
                                        float *restrict state)
{
    if ((input == NULL) || (output == NULL) || (state == NULL) ||
        ((uint32_t) input & (VLEN-1)) || ((uint32_t) output & (VLEN-1)) ||
        ((uint32_t) state & (VLEN-1)) || (n == 0))
    {
        return -1;
    }

    HVX_Vector zero_v = Q6_V_vzero();

    HVX_Vector b0_r_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&b0_r), zero_v);
    HVX_Vector b0_i_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&b0_i), zero_v);
    HVX_Vector b1_r_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&b1_r), zero_v);
    HVX_Vector b1_i_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&b1_i), zero_v);
    HVX_Vector b2_r_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&b2_r), zero_v);
    HVX_Vector b2_i_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&b2_i), zero_v);
    HVX_Vector a1_r_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&a1_r), zero_v);
    HVX_Vector a1_i_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&a1_i), zero_v);
    HVX_Vector a2_r_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&a2_r), zero_v);
    HVX_Vector a2_i_qf = Q6_Vqf32_vadd_VsfVsf(Q6_V_vsplat_R(*(int *)&a2_i), zero_v);

    /* Load initial states for all 16 channels.
     * Layout: [ch0_w1r, ch0_w1i, ..., ch15_w1r, ch15_w1i] (32 floats),
     *         [ch0_w2r, ch0_w2i, ..., ch15_w2r, ch15_w2i] (32 floats). */
    const HVX_Vector *state_ptr = (const HVX_Vector *)state;
    HVX_Vector w1_vec = state_ptr[0];
    HVX_Vector w2_vec = state_ptr[1];

    HVX_VectorPair w1_split = Q6_W_vdeal_VVR(w1_vec, w1_vec, -4);
    HVX_Vector w1_i_sf = Q6_V_hi_W(w1_split);
    HVX_Vector w1_r_sf = Q6_V_lo_W(w1_split);

    HVX_VectorPair w2_split = Q6_W_vdeal_VVR(w2_vec, w2_vec, -4);
    HVX_Vector w2_i_sf = Q6_V_hi_W(w2_split);
    HVX_Vector w2_r_sf = Q6_V_lo_W(w2_split);

    HVX_Vector w1_r_qf = Q6_Vqf32_vadd_VsfVsf(w1_r_sf, zero_v);
    HVX_Vector w1_i_qf = Q6_Vqf32_vadd_VsfVsf(w1_i_sf, zero_v);
    HVX_Vector w2_r_qf = Q6_Vqf32_vadd_VsfVsf(w2_r_sf, zero_v);
    HVX_Vector w2_i_qf = Q6_Vqf32_vadd_VsfVsf(w2_i_sf, zero_v);

    const HVX_UVector *src = (const HVX_UVector *)input;
    HVX_Vector *dst = (HVX_Vector *)output;

    /* Sequential over time (IIR feedback), but each iteration processes all
     * 16 channels in parallel via HVX vector lanes. */
    for (uint32_t i = 0; i < n; i++)
    {
        HVX_Vector x_vec = *src++;

        HVX_VectorPair x_split = Q6_W_vdeal_VVR(x_vec, x_vec, -4);
        HVX_Vector x_i_sf = Q6_V_hi_W(x_split);
        HVX_Vector x_r_sf = Q6_V_lo_W(x_split);

        HVX_Vector x_r_qf = Q6_Vqf32_vadd_VsfVsf(x_r_sf, zero_v);
        HVX_Vector x_i_qf = Q6_Vqf32_vadd_VsfVsf(x_i_sf, zero_v);

        /* y[n] = b0*x[n] + w1[n-1] */
        HVX_Vector b0x_r_qf, b0x_i_qf;
        complex_mult_qf32(b0_r_qf, b0_i_qf, x_r_qf, x_i_qf, &b0x_r_qf, &b0x_i_qf);

        HVX_Vector y_r_qf = Q6_Vqf32_vadd_Vqf32Vqf32(b0x_r_qf, w1_r_qf);
        HVX_Vector y_i_qf = Q6_Vqf32_vadd_Vqf32Vqf32(b0x_i_qf, w1_i_qf);

        /* w1[n] = b1*x[n] - a1*y[n] + w2[n-1] */
        HVX_Vector b1x_r_qf, b1x_i_qf;
        complex_mult_qf32(b1_r_qf, b1_i_qf, x_r_qf, x_i_qf, &b1x_r_qf, &b1x_i_qf);

        HVX_Vector a1y_r_qf, a1y_i_qf;
        complex_mult_qf32(a1_r_qf, a1_i_qf, y_r_qf, y_i_qf, &a1y_r_qf, &a1y_i_qf);

        HVX_Vector new_w1_r_qf = Q6_Vqf32_vadd_Vqf32Vqf32(
            Q6_Vqf32_vsub_Vqf32Vqf32(b1x_r_qf, a1y_r_qf), w2_r_qf);
        HVX_Vector new_w1_i_qf = Q6_Vqf32_vadd_Vqf32Vqf32(
            Q6_Vqf32_vsub_Vqf32Vqf32(b1x_i_qf, a1y_i_qf), w2_i_qf);

        /* w2[n] = b2*x[n] - a2*y[n] */
        HVX_Vector b2x_r_qf, b2x_i_qf;
        complex_mult_qf32(b2_r_qf, b2_i_qf, x_r_qf, x_i_qf, &b2x_r_qf, &b2x_i_qf);

        HVX_Vector a2y_r_qf, a2y_i_qf;
        complex_mult_qf32(a2_r_qf, a2_i_qf, y_r_qf, y_i_qf, &a2y_r_qf, &a2y_i_qf);

        w2_r_qf = Q6_Vqf32_vsub_Vqf32Vqf32(b2x_r_qf, a2y_r_qf);
        w2_i_qf = Q6_Vqf32_vsub_Vqf32Vqf32(b2x_i_qf, a2y_i_qf);

        w1_r_qf = new_w1_r_qf;
        w1_i_qf = new_w1_i_qf;

        HVX_Vector y_r_sf = Q6_Vsf_equals_Vqf32(y_r_qf);
        HVX_Vector y_i_sf = Q6_Vsf_equals_Vqf32(y_i_qf);

        HVX_VectorPair y_interleaved = Q6_W_vshuff_VVR(y_i_sf, y_r_sf, -4);
        *dst++ = Q6_V_lo_W(y_interleaved);
    }

    HVX_Vector w1_r_sf_out = Q6_Vsf_equals_Vqf32(w1_r_qf);
    HVX_Vector w1_i_sf_out = Q6_Vsf_equals_Vqf32(w1_i_qf);
    HVX_Vector w2_r_sf_out = Q6_Vsf_equals_Vqf32(w2_r_qf);
    HVX_Vector w2_i_sf_out = Q6_Vsf_equals_Vqf32(w2_i_qf);

    HVX_VectorPair w1_out = Q6_W_vshuff_VVR(w1_i_sf_out, w1_r_sf_out, -4);
    HVX_VectorPair w2_out = Q6_W_vshuff_VVR(w2_i_sf_out, w2_r_sf_out, -4);

    HVX_Vector *state_out_ptr = (HVX_Vector *)state;
    state_out_ptr[0] = Q6_V_lo_W(w1_out);
    state_out_ptr[1] = Q6_V_lo_W(w2_out);

    return 0;
}
#endif /* __HVX_ARCH__ >= 68 */
