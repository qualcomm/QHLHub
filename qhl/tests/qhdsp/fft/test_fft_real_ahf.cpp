/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_fft_real_ahf.cpp

@brief
    Accuracy test for qhdsp_hvx_r1dfft_ahf/qhdsp_hvx_r1difft_ahf (vector) function

=============================================================================**/
#include <iostream>
#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdint.h>
#if RUN_ON_HVX == 1
#if __HEXAGON_ARCH__ >= 68
#include "qhcomplex.h"
#include "qhmath.h"
#include "fft_float_real_test_data_HVX.h"
#include "qhdsp_test_common.h"
#include "qhdsp_hvx.h"
#include "qhdsp_hvx_common.h"
#include "qhl_common.h"   // SNR + measurement

#define MIN_FFT_WINDOW_SIZE 128
#define MAX_FFT_WINDOW_SIZE 8192

static qhl_cfloat16_a128_t fft_output_buff[MAX_FFT_WINDOW_SIZE];
static __fp16_a128_t       ifft_output_buff[MAX_FFT_WINDOW_SIZE];
static __fp16             *input_data_aligned;
static qhl_cfloat16_t     *twiddle1, *twiddle2;

static float* input_test_data_ptrs[] =
{
    fft_HVX_test_x128,
    fft_HVX_test_x256,
    fft_HVX_test_x512,
    fft_HVX_test_x1024,
    fft_HVX_test_x2048,
    fft_HVX_test_x4096,
    fft_HVX_test_x8192
};

static float complex* ref_test_data_ptrs[] =
{
    fft_HVX_test_y128,
    fft_HVX_test_y256,
    fft_HVX_test_y512,
    fft_HVX_test_y1024,
    fft_HVX_test_y2048,
    fft_HVX_test_y4096,
    fft_HVX_test_y8192
};

static void init(uint32_t n_points, uint32_t log2N, float *input)
{
    twiddle1 = (qhl_cfloat16_t*) memalign(128, n_points*sizeof(qhl_cfloat16_t)/2);
    twiddle2 = (qhl_cfloat16_t*) memalign(128, n_points*sizeof(qhl_cfloat16_t)/2);
    input_data_aligned = (__fp16*) memalign(128, n_points*sizeof(__fp16));

    ASSERT_TRUE(twiddle1 && twiddle2 && input_data_aligned);

    qhdsp_hvx_fft_gen_twiddles_real_achf(twiddle1, twiddle2, n_points, log2N);

    float *fptr = input;
    __fp16 *hptr = input_data_aligned;

    for (uint32_t i = 0; i < n_points; i++)
        *hptr++ = (__fp16)(*fptr++);
}

static void cleanup()
{
    free(twiddle1);
    free(twiddle2);
    free(input_data_aligned);
}

static void run_accuracy(uint32_t n_points,
                         float *input_ref_f32,
                         float complex *ref_fft_f32)
{
    uint32_t log2N = (uint32_t) qhmath_log2_f(n_points);
    init(n_points, log2N, input_ref_f32);

    // FFT in half precision
    qhdsp_hvx_r1dfft_ahf(input_data_aligned, n_points,
                         twiddle1, twiddle2,
                         fft_output_buff);

    // expand result fp16→fp32
    float complex *expanded_fft = (float complex*) malloc(n_points*sizeof(float complex));
    ASSERT_TRUE(expanded_fft);

    __fp16 *src = (__fp16*) fft_output_buff;
    float *dst  = (float*) expanded_fft;

    for (uint32_t i = 0; i < n_points; i++)
    {
        *dst++ = (float)src[0];
        *dst++ = (float)src[1];
        src += 2;
    }

    float snr_fft = calculate_SNR_sf(ref_fft_f32, expanded_fft, n_points);
    EXPECT_GT(snr_fft, 0.0f);

    // IFFT
    qhdsp_hvx_r1difft_ahf(fft_output_buff, n_points,
                          twiddle1, twiddle2,
                          ifft_output_buff);

    float complex *expanded_ifft = (float complex*) malloc(n_points*sizeof(float complex));
    ASSERT_TRUE(expanded_ifft);

    src = (__fp16*) ifft_output_buff;
    dst = (float*) expanded_ifft;

    for (uint32_t i = 0; i < n_points; i++)
        *dst++ = (float)(*src++);   // only real (because r1difft pack)

    float snr_ifft = calculate_SNR_sf((float complex*)input_ref_f32,
                                     expanded_ifft,
                                     n_points/2);
    EXPECT_GT(snr_ifft, 0.0f);

    free(expanded_fft);
    free(expanded_ifft);
    cleanup();
}

TEST(HalfFloatFFTRealHVX, Size128)  { run_accuracy(128,  input_test_data_ptrs[0], ref_test_data_ptrs[0]); }
TEST(HalfFloatFFTRealHVX, Size256)  { run_accuracy(256,  input_test_data_ptrs[1], ref_test_data_ptrs[1]); }
TEST(HalfFloatFFTRealHVX, Size512)  { run_accuracy(512,  input_test_data_ptrs[2], ref_test_data_ptrs[2]); }
TEST(HalfFloatFFTRealHVX, Size1024) { run_accuracy(1024, input_test_data_ptrs[3], ref_test_data_ptrs[3]); }
TEST(HalfFloatFFTRealHVX, Size2048) { run_accuracy(2048, input_test_data_ptrs[4], ref_test_data_ptrs[4]); }
TEST(HalfFloatFFTRealHVX, Size4096) { run_accuracy(4096, input_test_data_ptrs[5], ref_test_data_ptrs[5]); }
TEST(HalfFloatFFTRealHVX, Size8192) { run_accuracy(8192, input_test_data_ptrs[6], ref_test_data_ptrs[6]); }

#else
#include <gtest/gtest.h>
TEST(HalfFloatFFTRealHVX, Unsupported) {
    GTEST_SKIP() << "HVX float16 not supported.";
}
#endif

int main(int argc,char**argv){
    ::testing::InitGoogleTest(&argc,argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No scalar kernel supported for qhl_fft_real_ahf\n";
    return 0; }
#endif // RUN_ON_HVX == 1
