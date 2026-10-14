/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_fft_complex_ahf.cpp

@brief
    Accuracy test for qhdsp_hvx_c1dfft_ahf/qhdsp_hvx_c1difft_ahf (vector) function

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
#include "fft_float_complex_test_data_HVX.h"
#include "qhdsp_test_common.h"
#include "qhdsp_hvx.h"
#include "qhdsp_hvx_common.h"
#include "qhl_common.h"

#define MIN_FFT_WINDOW_SIZE 64
#define MAX_FFT_WINDOW_SIZE 4096

static qhl_cfloat16_a128_t fft_output_buff[MAX_FFT_WINDOW_SIZE];
static qhl_cfloat16_a128_t ifft_output_buff[MAX_FFT_WINDOW_SIZE];

static qhl_cfloat16_t *input_data_aligned;
static qhl_cfloat16_t *twiddles;

static float complex* input_test_data_ptrs[] =
{
    fft_complex_HVX_test_x64,
    fft_complex_HVX_test_x128,
    fft_complex_HVX_test_x256,
    fft_complex_HVX_test_x512,
    fft_complex_HVX_test_x1024,
    fft_complex_HVX_test_x2048,
    fft_complex_HVX_test_x4096
};

static float complex* ref_test_data_ptrs[] =
{
    fft_complex_HVX_test_y64,
    fft_complex_HVX_test_y128,
    fft_complex_HVX_test_y256,
    fft_complex_HVX_test_y512,
    fft_complex_HVX_test_y1024,
    fft_complex_HVX_test_y2048,
    fft_complex_HVX_test_y4096
};

static void init(uint32_t n_points, uint32_t log2N, float complex *input)
{
    twiddles = (qhl_cfloat16_t*) memalign(128, n_points*sizeof(qhl_cfloat16_t));
    input_data_aligned = (qhl_cfloat16_t*) memalign(128, n_points*sizeof(qhl_cfloat16_t));
    ASSERT_TRUE(twiddles && input_data_aligned);

    qhdsp_hvx_fft_gen_twiddles_complex_achf(twiddles, n_points, log2N);

    float *sp = (float*) input;
    __fp16 *hp = (__fp16*) input_data_aligned;

    for (uint32_t i=0; i<n_points; i++)
    {
        *hp++ = (__fp16)(*sp++); // real
        *hp++ = (__fp16)(*sp++); // imag
    }
}

static void cleanup()
{
    free(twiddles);
    free(input_data_aligned);
}

static void run_accuracy(uint32_t n_points,
                         float complex *input_ref_f32,
                         float complex *ref_fft_f32)
{
    uint32_t log2N = (uint32_t) qhmath_log2_f(n_points);
    init(n_points, log2N, input_ref_f32);

    // FFT
    qhdsp_hvx_c1dfft_ahf(input_data_aligned, n_points,
                         twiddles, fft_output_buff);

    float complex *expanded_fft = (float complex*) malloc(n_points*sizeof(float complex));
    ASSERT_TRUE(expanded_fft);

    __fp16 *src = (__fp16*) fft_output_buff;
    float *dst = (float*) expanded_fft;

    for (uint32_t i=0;i<n_points;i++)
    {
        *dst++ = (float)src[0];
        *dst++ = (float)src[1];
        src += 2;
    }

    float snr_fft = calculate_SNR_sf(ref_fft_f32, expanded_fft, n_points);
    EXPECT_GT(snr_fft, 0.0f);

    // IFFT
    qhdsp_hvx_c1difft_ahf(fft_output_buff, n_points,
                          twiddles, ifft_output_buff);

    float complex *expanded_ifft = (float complex*) malloc(n_points*sizeof(float complex));
    ASSERT_TRUE(expanded_ifft);

    src = (__fp16*) ifft_output_buff;
    dst = (float*) expanded_ifft;

    for (uint32_t i=0;i<n_points;i++)
    {
        *dst++ = (float)src[0];
        *dst++ = (float)src[1];
        src += 2;
    }

    float snr_ifft = calculate_SNR_sf(input_ref_f32,
                                      expanded_ifft,
                                      n_points);
    EXPECT_GT(snr_ifft, 0.0f);

    free(expanded_fft);
    free(expanded_ifft);
    cleanup();
}

TEST(HalfFloatFFTComplexHVX, Size64)   { run_accuracy(64,   input_test_data_ptrs[0], ref_test_data_ptrs[0]); }
TEST(HalfFloatFFTComplexHVX, Size128)  { run_accuracy(128,  input_test_data_ptrs[1], ref_test_data_ptrs[1]); }
TEST(HalfFloatFFTComplexHVX, Size256)  { run_accuracy(256,  input_test_data_ptrs[2], ref_test_data_ptrs[2]); }
TEST(HalfFloatFFTComplexHVX, Size512)  { run_accuracy(512,  input_test_data_ptrs[3], ref_test_data_ptrs[3]); }
TEST(HalfFloatFFTComplexHVX, Size1024) { run_accuracy(1024, input_test_data_ptrs[4], ref_test_data_ptrs[4]); }
TEST(HalfFloatFFTComplexHVX, Size2048) { run_accuracy(2048, input_test_data_ptrs[5], ref_test_data_ptrs[5]); }
TEST(HalfFloatFFTComplexHVX, Size4096) { run_accuracy(4096, input_test_data_ptrs[6], ref_test_data_ptrs[6]); }

#else
#include <gtest/gtest.h>
TEST(HalfFloatFFTComplexHVX, Unsupported) {
    GTEST_SKIP() << "HVX float16 not supported.";
}
#endif

int main(int argc,char**argv){
    ::testing::InitGoogleTest(&argc,argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No scalar kernel supported for qhl_fft_complex_ahf\n";
    return 0; }
#endif // RUN_ON_HVX == 1
