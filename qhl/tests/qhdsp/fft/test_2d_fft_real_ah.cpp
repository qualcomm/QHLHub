/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_2d_fft_real_ah.cpp

@brief
    Accuracy test for qhdsp_hvx_acw_r2dfft_aub/qhdsp_hvx_aub_r2difft_acw (vector) function

=============================================================================**/
#include <iostream>
#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdint.h>
#if RUN_ON_HVX == 1
#include "qhcomplex.h"
#include "qhmath.h"
#include "fft_fxp_complex_test_data_HVX.h"
#include "qhdsp_test_common.h"
#include "qhdsp_hvx.h"
#include "qhdsp_hvx_common.h"
#include "qhl_common.h"

#define MAX_FFT_WINDOW_SIZE 4096
#define FFT_WINDOW_SIZE     256

static int64_t *fft_output_buff = nullptr;
static uint8_t *input_data_aligned = nullptr;
static uint8_t *ifft_output_buff = nullptr;
static int64_t *ref_data = nullptr;
static int32_t *twiddle1, *twiddle2;

static void init(uint32_t N, uint32_t log2N)
{
    fft_output_buff = (int64_t*) memalign(128, MAX_FFT_WINDOW_SIZE*MAX_FFT_WINDOW_SIZE*sizeof(int64_t));
    input_data_aligned = (uint8_t*) memalign(128, MAX_FFT_WINDOW_SIZE*MAX_FFT_WINDOW_SIZE*sizeof(uint8_t));
    ifft_output_buff = (uint8_t*) memalign(128, MAX_FFT_WINDOW_SIZE*MAX_FFT_WINDOW_SIZE*sizeof(uint8_t));
    ref_data = (int64_t*) memalign(128, MAX_FFT_WINDOW_SIZE*MAX_FFT_WINDOW_SIZE*sizeof(int64_t));

    ASSERT_TRUE(fft_output_buff && input_data_aligned && ifft_output_buff && ref_data);

#ifndef SIM_RUN
    const char *input_file_path =
        "/vendor/qhl_hvx/qhdsp_hvx/fft/test_data/2D_FFT_inputs/fft2D_fxp_real_test_data_HVX_in256x256.dat";
#else
	const char *input_file_path =
        "./../tests/qhdsp/fft/test_data/2D_FFT_inputs/fft2D_fxp_real_test_data_HVX_in256x256.dat";
#endif		
		


#ifndef SIM_RUN
    const char *ref_file_path =
        "/vendor/qhl_hvx/qhdsp_hvx/fft/test_data/2D_FFT_refs/fft2D_fxp_real_test_data_HVX_out256x256_REF.dat";
#else		
    const char *ref_file_path =
        "../../tests/qhdsp/fft/test_data/2D_FFT_refs/fft2D_fxp_real_test_data_HVX_out256x256_REF.dat";
#endif

    FILE *fp_in = fopen(input_file_path, "rb");
	if (!fp_in) 
	{
        fp_in = fopen("/usr/qhl_hvx/qhdsp_hvx/fft/test_data/2D_FFT_inputs/fft2D_fxp_real_test_data_HVX_in256x256.dat", "rb"); //For LE targets
    }	
    ASSERT_TRUE(fp_in);
    
	FILE *fp_ref = fopen(ref_file_path, "rb");
	if (!fp_ref) 
	{
        fp_ref = fopen("/usr/qhl_hvx/qhdsp_hvx/fft/test_data/2D_FFT_refs/fft2D_fxp_real_test_data_HVX_out256x256_REF.dat", "rb"); //For LE targets
    }	 
    ASSERT_TRUE(fp_ref);

    uint8_t *pi = input_data_aligned;
    int64_t *pr = ref_data;

    for (uint32_t i=0; i<N; i++)
    {
        fread(pi, sizeof(uint8_t), N, fp_in);
        fread(pr, sizeof(int64_t), N, fp_ref);
        pi += N;
        pr += N;
    }
    fclose(fp_in);
    fclose(fp_ref);

    twiddle1 = (int32_t*) memalign(128, N*sizeof(int32_t));
    twiddle2 = (int32_t*) memalign(128, (N*sizeof(int32_t))/2);
    ASSERT_TRUE(twiddle1 && twiddle2);

    qhdsp_hvx_2D_fft_gen_twiddles_real_ach(twiddle1, twiddle2, N, log2N);
}

static void cleanup(){
    free(fft_output_buff);
    free(input_data_aligned);
    free(ifft_output_buff);
    free(ref_data);
    free(twiddle1);
    free(twiddle2);
}

TEST(FXP2DFFT_HVX, Accuracy)
{
    const uint32_t N = FFT_WINDOW_SIZE;
    uint32_t log2N = (uint32_t) qhmath_log2_f(N);

    init(N, log2N);

    // FFT
    qhdsp_hvx_acw_r2dfft_aub(input_data_aligned, N, twiddle1, twiddle2, fft_output_buff);
    float snr_fft = calculate_SNR32((int complex*)ref_data, (int complex*)fft_output_buff, N*N);
    EXPECT_GT(snr_fft, 0.0f) << "Low FFT SNR";

    // IFFT
    qhdsp_hvx_aub_r2difft_acw(fft_output_buff, N, twiddle1, twiddle2, ifft_output_buff);
    float snr_ifft = calculate_SNR8((const char complex*)input_data_aligned,
                                   (char complex*)ifft_output_buff,
                                   N*N);
    EXPECT_GT(snr_ifft, 0.0f) << "Low IFFT SNR";

    cleanup();
}

int main(int argc,char**argv){
    ::testing::InitGoogleTest(&argc,argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No scalar kernel supported for qhl_2d_fft_real_ah\n";
    return 0; }
#endif // RUN_ON_HVX == 1
