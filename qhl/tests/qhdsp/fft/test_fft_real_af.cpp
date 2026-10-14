/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_fft_real_af.cpp

@brief
    Accuracy test for qhdsp_hvx_r1dfft_ahf(vector) and 
    qhdsp_r1dfft_ahf (scalar) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <stdint.h>

#include "qhcomplex.h"
#include "qhmath.h"
#if (RUN_ON_HVX == 1)
#include "fft_float_real_test_data_HVX.h"
#include "qhdsp_hvx.h"
#include "qhdsp_hvx_common.h"
#else
#include "qhdsp.h"
#include "qhdsp_fft_internal.h"
#include "test_data/fft_real_test_data.h"
#include "qhdsp_fft_real.h"
#include "qhdsp_ifft_real.h"
#include "qhdsp_common.h"
#include "qhl_types.h"
#endif
#include "qhl_common.h"
#include "qhdsp_test_common.h"

#if (RUN_ON_HVX == 1)
static void qhl_fft_gen_twiddles_real_achf(qhl_cfloat16_t *twiddle1, qhl_cfloat16_t *twiddle2, uint32_t np, uint32_t log2np){
    qhdsp_hvx_fft_gen_twiddles_real_achf(twiddle1, twiddle2, np, log2np);
}
static int32_t qhl_r1dfft_ahf(const __fp16* input, uint32_t n_points, const qhl_cfloat16_t *Wt1, const qhl_cfloat16_t *Wt2, qhl_cfloat16_t *output){
    return qhdsp_hvx_r1dfft_ahf(input, n_points, Wt1, Wt2, output);
}
static int32_t qhl_r1difft_ahf(const qhl_cfloat16_t *input, uint32_t n_points, const qhl_cfloat16_t *Wt1, const qhl_cfloat16_t *Wt2, __fp16 *output){
    return qhdsp_hvx_r1difft_ahf(input, n_points, Wt1, Wt2, output);
}
#else
static void qhl_fft_gen_twiddles_real_achf(float complex *twiddle1, float complex *twiddle2, uint32_t np, uint32_t log2np){
     qhdsp_fft_gen_twiddles_real_acf(twiddle1, twiddle2, np, log2np);
}
static void qhl_r1dfft_ahf(const float * input, int32_t n_points, const float complex *Wt1, const float complex *Wt2, float complex *output){
    return qhdsp_acf_r1dfft_af(input, n_points, Wt1, Wt2, output);
}
static void qhl_r1difft_ahf(const float complex* input, int32_t n_points, const float complex *Wt1, const float complex *Wt2, float *output){
    return qhdsp_af_r1difft_acf(input, n_points, Wt1, Wt2, output);
}
#endif

static void run_accuracy(uint32_t n_points,
                         float *input_ref_f32,
                         float complex *ref_fft_f32)
{
    uint32_t log2N = (uint32_t)qhmath_log2_f(n_points);
#if (RUN_ON_HVX ==1)
    qhl_cfloat16_t *twiddle1 = (qhl_cfloat16_t *)memalign(128, n_points * sizeof(qhl_cfloat16_t) / 2);
    qhl_cfloat16_t *twiddle2 = (qhl_cfloat16_t *)memalign(128, n_points * sizeof(qhl_cfloat16_t) / 2);
    __fp16         *input    = (__fp16 *)memalign(128, n_points * sizeof(__fp16));
    qhl_cfloat16_t *fft_out  = (qhl_cfloat16_t *)memalign(128, n_points * sizeof(qhl_cfloat16_t));
    __fp16         *ifft_out = (__fp16 *)memalign(128, n_points * sizeof(__fp16));
#else
    float *input = (float *)memalign(n_points*sizeof(float), n_points*sizeof(float));
    float complex *fft_out = (float complex *)memalign(sizeof(float complex), n_points*sizeof(float complex));
    float complex *twiddle1 = (float complex *)memalign(sizeof(float complex), 3*n_points*sizeof(float complex)/8);
    float complex *twiddle2 = (float complex *)memalign(sizeof(float complex), n_points/2*sizeof(float complex));
    float *ifft_out = (float *)memalign(sizeof(float), n_points*sizeof(float));
#endif

    ASSERT_TRUE(twiddle1 && twiddle2 && input && fft_out && ifft_out);

    qhl_fft_gen_twiddles_real_achf(twiddle1, twiddle2, n_points, log2N);

    for (uint32_t i = 0; i < n_points; i++)
        input[i] = (__fp16)input_ref_f32[i];

    qhl_r1dfft_ahf(input, n_points, twiddle1, twiddle2, fft_out);   
    float complex *expanded_fft = (float complex *)malloc(n_points * sizeof(float complex));
    ASSERT_TRUE(expanded_fft);

#if (RUN_ON_HVX == 1)
    const __fp16 *src = (const __fp16 *)fft_out;
    float        *dst = (float *)expanded_fft;
    for (uint32_t i = 0; i < n_points; i++)
    {
        *dst++ = (float)src[0];
        *dst++ = (float)src[1];
        src += 2;
    }
#else
    memcpy(expanded_fft, fft_out, n_points * sizeof(float complex));
#endif

    float snr_fft = calculate_SNR_sf(ref_fft_f32, expanded_fft, n_points);
    EXPECT_GT(snr_fft, 0.0f);
    free(expanded_fft);

    qhl_r1difft_ahf(fft_out, n_points, twiddle1, twiddle2, ifft_out);
 
    float complex *expanded_ifft = (float complex *)malloc(n_points * sizeof(float));
    ASSERT_TRUE(expanded_ifft);

#if (RUN_ON_HVX == 1)
    src = ifft_out;
    dst = (float *)expanded_ifft;
    for (uint32_t i = 0; i < n_points; i++)
        *dst++ = (float)(*src++);
#else
    memcpy(expanded_ifft, ifft_out, n_points * sizeof(float));
#endif

    float snr_ifft = calculate_SNR_sf((float complex *)input_ref_f32, expanded_ifft, n_points / 2);
    EXPECT_GT(snr_ifft, 0.0f);
    free(expanded_ifft);

    free(twiddle1);
    free(twiddle2);
    free(input);
    free(fft_out);
    free(ifft_out);
}

TEST(HalfFloatFFTRealHVX, ValidInputs)
{
  #if (RUN_ON_HVX == 1)
    const struct { uint32_t n; float *x; float complex *y; } cases[] = {
        { 128,  fft_HVX_test_x128,  fft_HVX_test_y128  },
        { 256,  fft_HVX_test_x256,  fft_HVX_test_y256  },
        { 512,  fft_HVX_test_x512,  fft_HVX_test_y512  },
        { 1024, fft_HVX_test_x1024, fft_HVX_test_y1024 },
        { 2048, fft_HVX_test_x2048, fft_HVX_test_y2048 },
        { 4096, fft_HVX_test_x4096, fft_HVX_test_y4096 },
        { 8192, fft_HVX_test_x8192, fft_HVX_test_y8192 },
    };
    #else
    	 const struct { uint32_t n; float *x; float complex *y; } cases[] = {        
          {8,fft_test_x8, fft_test_y8},
          {16,fft_test_x16, fft_test_y16},
          {32,fft_test_x32, fft_test_y32},
          {64,fft_test_x64, fft_test_y64},
          {128,fft_test_x128, fft_test_y128},
          {256,fft_test_x256, fft_test_y256},
          {512,fft_test_x512, fft_test_y512},
          {1024,fft_test_x1024, fft_test_y1024},
          {2048,fft_test_x2048, fft_test_y2048},
          {4096,fft_test_x4096, fft_test_y4096},
       };
    #endif
    const size_t num_cases = sizeof(cases) / sizeof(cases[0]);
    for (size_t i = 0; i < num_cases; ++i)
        run_accuracy(cases[i].n, cases[i].x, cases[i].y);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    #if (RUN_ON_HVX == 1)
        #if __HEXAGON_ARCH__ >= 68    
            return RUN_ALL_TESTS();
        #else
            std::cout<<"HVX float not supported on this architecture\n";
        #endif
    #else
        return RUN_ALL_TESTS();
    #endif
}
