/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_fft_complex_opt_af.cpp

@brief
    Accuracy test for qhdsp_hvx_c1dfft_af_asm_opt/qhdsp_hvx_c1difft_af (vector) function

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

static cfloat_a128_t fft_output_buff[MAX_FFT_WINDOW_SIZE];
static cfloat_a128_t fft_temp_output_buff[MAX_FFT_WINDOW_SIZE];
static cfloat_a128_t ifft_output_buff[MAX_FFT_WINDOW_SIZE];

static float complex *input_data_aligned;
static unsigned int *twiddles_opt;
static float complex *twiddles;

static float complex* input_test_data_ptrs[] = {
    fft_complex_HVX_test_x64,
    fft_complex_HVX_test_x128,
    fft_complex_HVX_test_x256,
    fft_complex_HVX_test_x512,
    fft_complex_HVX_test_x1024,
    fft_complex_HVX_test_x2048,
    fft_complex_HVX_test_x4096
};
static float complex* ref_test_data_ptrs[] = {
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
    twiddles_opt = (unsigned int*) memalign(128, (3*n_points + (2*n_points)/32) * sizeof(unsigned int));
    twiddles     = (float complex*) memalign(128, n_points*sizeof(float complex));
    input_data_aligned = (float complex*) memalign(128, n_points*sizeof(float complex));

    ASSERT_TRUE(twiddles_opt && twiddles && input_data_aligned);

    qhdsp_hvx_fft_gen_twiddles_complex_acqf32(twiddles_opt, n_points);
    qhdsp_hvx_fft_gen_twiddles_complex_acf(twiddles, n_points, log2N);

    memcpy(input_data_aligned, input, n_points*sizeof(float complex));
}

static void cleanup()
{
    free(twiddles_opt);
    free(twiddles);
    free(input_data_aligned);
}

static void run_accuracy(uint32_t n_points, float complex *input, float complex *ref)
{
    uint32_t log2N = (uint32_t) qhmath_log2_f(n_points);

    init(n_points, log2N, input);

    float complex *out  = fft_output_buff;
    float complex *temp = fft_temp_output_buff;

    // FFT ASM optimized
    qhdsp_hvx_c1dfft_af_asm_opt(input_data_aligned, n_points,
                                (const float*) twiddles_opt, out, temp);
    float snr_fft = calculate_SNR_sf(ref, fft_output_buff, n_points);
    EXPECT_GT(snr_fft, 0.0f);

    // IFFT
    qhdsp_hvx_c1difft_af(fft_output_buff, n_points, twiddles, ifft_output_buff);
    float snr_ifft = calculate_SNR_sf(input_data_aligned, ifft_output_buff, n_points);
    EXPECT_GT(snr_ifft, 0.0f);

    cleanup();
}

TEST(FloatFFTComplexHVX_AsmOpt, Size64)   { run_accuracy(64,   input_test_data_ptrs[0], ref_test_data_ptrs[0]); }
TEST(FloatFFTComplexHVX_AsmOpt, Size128)  { run_accuracy(128,  input_test_data_ptrs[1], ref_test_data_ptrs[1]); }
TEST(FloatFFTComplexHVX_AsmOpt, Size256)  { run_accuracy(256,  input_test_data_ptrs[2], ref_test_data_ptrs[2]); }
TEST(FloatFFTComplexHVX_AsmOpt, Size512)  { run_accuracy(512,  input_test_data_ptrs[3], ref_test_data_ptrs[3]); }
TEST(FloatFFTComplexHVX_AsmOpt, Size1024) { run_accuracy(1024, input_test_data_ptrs[4], ref_test_data_ptrs[4]); }
TEST(FloatFFTComplexHVX_AsmOpt, Size2048) { run_accuracy(2048, input_test_data_ptrs[5], ref_test_data_ptrs[5]); }
TEST(FloatFFTComplexHVX_AsmOpt, Size4096) { run_accuracy(4096, input_test_data_ptrs[6], ref_test_data_ptrs[6]); }

#else
#include <gtest/gtest.h>
TEST(FloatFFTComplexHVX_AsmOpt, Unsupported) {
    GTEST_SKIP() << "HVX float not supported.";
}
#endif

int main(int argc,char**argv){ ::testing::InitGoogleTest(&argc,argv); return RUN_ALL_TESTS(); }
#else
int main() {
    std::cout<<"No scalar kernel supported for qhl_fft_complex_opt_af\n";
    return 0; }
#endif // RUN_ON_HVX == 1
