/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_2d_fft_real_af.cpp

@brief
    Accuracy test for qhdsp_hvx_r2dfft_af/qhdsp_hvx_r2difft_af (vector) function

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
#include "qhdsp_test_common.h"
#include "qhdsp_hvx.h"
#include "qhdsp_hvx_common.h"
#include "qhl_common.h" 

#define MAX_FFT_WINDOW_SIZE 4096
#define FFT_WINDOW_SIZE     256
#ifdef RUN_ON_ADSP
#define NUM_FFT_CALLS 100
#else
#define NUM_FFT_CALLS 10
#endif

static float complex *fft_output_buff = nullptr;
static float *input_data_aligned      = nullptr;
static float *ifft_output_buff        = nullptr;
static float complex *ref_data        = nullptr;
static float complex *twiddle1, *twiddle2;

static void init(uint32_t n_points, uint32_t log2N)
{
    fft_output_buff = (float complex*) memalign(128, MAX_FFT_WINDOW_SIZE * MAX_FFT_WINDOW_SIZE * sizeof(float complex));
    input_data_aligned = (float*) memalign(128, MAX_FFT_WINDOW_SIZE * MAX_FFT_WINDOW_SIZE * sizeof(float));
    ifft_output_buff = (float*) memalign(128, MAX_FFT_WINDOW_SIZE * MAX_FFT_WINDOW_SIZE * sizeof(float));
    ref_data = (float complex*) memalign(128, MAX_FFT_WINDOW_SIZE * MAX_FFT_WINDOW_SIZE * sizeof(float complex));

    ASSERT_TRUE(fft_output_buff && input_data_aligned && ifft_output_buff && ref_data) 
        << "Memory alloc failed";

#ifndef SIM_RUN
    const char *input_file_path =
        "/vendor/qhl_hvx/qhdsp_hvx/fft/test_data/2D_FFT_inputs/fft2D_float_real_test_data_HVX_in256x256.dat";
#else
	const char *input_file_path =
        "./../tests/qhdsp/fft/test_data/2D_FFT_inputs/fft2D_float_real_test_data_HVX_in256x256.dat";
#endif		
		


#ifndef SIM_RUN
    const char *ref_file_path =
        "/vendor/qhl_hvx/qhdsp_hvx/fft/test_data/2D_FFT_refs/fft2D_float_real_test_data_HVX_out256x256_REF.dat";
#else		
    const char *ref_file_path =
        "../../tests/qhdsp/fft/test_data/2D_FFT_refs/fft2D_float_real_test_data_HVX_out256x256_REF.dat";
#endif

    FILE *fp_in = fopen(input_file_path, "rb");
	if (!fp_in) 
	{
        fp_in = fopen("/usr/qhl_hvx/qhdsp_hvx/fft/test_data/2D_FFT_inputs/fft2D_float_real_test_data_HVX_in256x256.dat", "rb"); //For LE targets
    }		
    ASSERT_TRUE(fp_in != nullptr);

    FILE *fp_ref = fopen(ref_file_path, "rb");
	if (!fp_ref) 
	{
        fp_ref = fopen("/usr/qhl_hvx/qhdsp_hvx/fft/test_data/2D_FFT_refs/fft2D_float_real_test_data_HVX_out256x256_REF.dat", "rb"); //For LE targets
    }	
    ASSERT_TRUE(fp_ref != nullptr);

    float *p_in_data = input_data_aligned;
    float complex *p_ref_data = ref_data;

    for (uint32_t i = 0; i < n_points; i++)
    {
        fread(p_in_data,  sizeof(float),        n_points, fp_in);
        fread(p_ref_data, sizeof(float complex), n_points, fp_ref);
        p_in_data  += n_points;
        p_ref_data += n_points;
    }
    fclose(fp_in);
    fclose(fp_ref);

    twiddle1 = (float complex*) memalign(128, n_points * sizeof(float complex));
    twiddle2 = (float complex*) memalign(128, (n_points * sizeof(float complex)) / 2);

    ASSERT_TRUE(twiddle1 && twiddle2);
    qhdsp_hvx_2D_fft_gen_twiddles_real_acf(twiddle1, twiddle2, n_points, log2N);
}

static void cleanup()
{
    free(fft_output_buff);
    free(input_data_aligned);
    free(ifft_output_buff);
    free(ref_data);
    free(twiddle1);
    free(twiddle2);
}

TEST(Float2DFFT_HVX, Accuracy)
{
    const uint32_t N = FFT_WINDOW_SIZE;
    uint32_t log2N = (uint32_t) qhmath_log2_f(N);

    init(N, log2N);

    // FFT
    qhdsp_hvx_r2dfft_af(input_data_aligned, N, twiddle1, twiddle2, fft_output_buff);
    float snr_fft = calculate_SNR_sf(ref_data, fft_output_buff, N * N);
    EXPECT_GT(snr_fft, 0.0f) << "Low FFT SNR";

    // IFFT
    qhdsp_hvx_r2difft_af(fft_output_buff, N, twiddle1, twiddle2, ifft_output_buff);
    float snr_ifft = calculate_SNR_sf((float complex*)input_data_aligned,
                                      (float complex*)ifft_output_buff,
                                      N * N / 2);
    EXPECT_GT(snr_ifft, 0.0f) << "Low IFFT SNR";

    cleanup();
}

#else
#include <gtest/gtest.h>
TEST(Float2DFFT_HVX, NotSupported) {
    GTEST_SKIP() << "HVX float not supported.";
}
#endif

int main(int argc,char**argv){
    ::testing::InitGoogleTest(&argc,argv);
    return RUN_ALL_TESTS();
}
#else
int main() { 
    std::cout<<"No scalar kernel supported for qhl_2d_fft_real_af\n";
    return 0; }
#endif // RUN_ON_HVX == 1
