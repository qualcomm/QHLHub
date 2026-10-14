/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_2d_fft_real_ahf.cpp

@brief
    Accuracy test for qhdsp_hvx_r2dfft_ahf/qhdsp_hvx_r2difft_ahf (vector) function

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

// Buffers exactly as original
static qhl_cfloat16_a128_t fft_output_buff[MAX_FFT_WINDOW_SIZE * MAX_FFT_WINDOW_SIZE];
static __fp16_a128_t       input_data_aligned[MAX_FFT_WINDOW_SIZE * MAX_FFT_WINDOW_SIZE * 2];
static __fp16_a128_t       ifft_output_buff[MAX_FFT_WINDOW_SIZE * MAX_FFT_WINDOW_SIZE];
static float complex       ref_data[MAX_FFT_WINDOW_SIZE * MAX_FFT_WINDOW_SIZE];

static qhl_cfloat16_t *twiddle1, *twiddle2;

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

static __fp16 scale_factors[] = {
    (__fp16)(32768.0 / (float)(1u << (2 * 7))),
    (__fp16)(32768.0 / (float)(1u << (2 * 8))),
    (__fp16)(32768.0 / (float)(1u << (2 * 9))),
    (__fp16)(32768.0 / (float)(1u << (2 * 10))),
    (__fp16)(32768.0 / (float)(1u << (2 * 11)))
};

static __fp16 recip_scale_factors[] = {
    (__fp16)((float)(1u << (2 * 7)) / 32768.0f),
    (__fp16)((float)(1u << (2 * 8)) / 32768.0f),
    (__fp16)((float)(1u << (2 * 9)) / 32768.0f),
    (__fp16)((float)(1u << (2 * 10)) / 32768.0f),
    (__fp16)((float)(1u << (2 * 11)) / 32768.0f)
};


static void init(uint32_t N, uint32_t log2N)
{
    FILE *fp_in = fopen(input_file_path, "rb");
	if (!fp_in) 
	{
        fp_in = fopen("/usr/qhl_hvx/qhdsp_hvx/fft/test_data/2D_FFT_inputs/fft2D_float_real_test_data_HVX_in256x256.dat", "rb"); //For LE targets
    }		
    ASSERT_TRUE(fp_in);
    FILE *fp_ref = fopen(ref_file_path, "rb");
	if (!fp_ref) 
	{
        fp_ref = fopen("/usr/qhl_hvx/qhdsp_hvx/fft/test_data/2D_FFT_refs/fft2D_float_real_test_data_HVX_out256x256_REF.dat", "rb"); //For LE targets
    }		
    ASSERT_TRUE(fp_ref);

    __fp16 *pin = input_data_aligned;
    float complex *pref = ref_data;
    float tmp;

    for (uint32_t i = 0; i < N; i++)
    {
        for (uint32_t j = 0; j < N; j++)
        {
            fread(&tmp, sizeof(float), 1, fp_in);
            *pin++ = (__fp16)tmp;
        }
        fread(pref, sizeof(float complex), N, fp_ref);
        pref += N;
    }
    fclose(fp_in);
    fclose(fp_ref);

    twiddle1 = (qhl_cfloat16_t*) memalign(128, N * sizeof(qhl_cfloat16_t));
    twiddle2 = (qhl_cfloat16_t*) memalign(128, (N * sizeof(qhl_cfloat16_t))/2);

    ASSERT_TRUE(twiddle1 && twiddle2);
    qhdsp_hvx_2D_fft_gen_twiddles_real_achf(twiddle1, twiddle2, N, log2N);
}

static void cleanup() {
    free(twiddle1);
    free(twiddle2);
}

TEST(HalfFloat2DFFT_HVX, Accuracy)
{
    const uint32_t N = FFT_WINDOW_SIZE;
    uint32_t log2N = (uint32_t) qhmath_log2_f(N);

    init(N, log2N);

    // ---- FFT ----
    qhdsp_hvx_r2dfft_ahf(input_data_aligned, N, twiddle1, twiddle2,
                         fft_output_buff, &scale_factors[log2N - 7]);

    // Expand fp16 complex → float complex
    float complex *fft_f = (float complex*) malloc(N * N * sizeof(float complex));
    ASSERT_TRUE(fft_f);
    const __fp16 *p16 = (__fp16*) fft_output_buff;
    float *pF = (float*) fft_f;

    for (uint32_t i = 0; i < N*N; i++)
    {
        *pF++ = (float)p16[0];
        *pF++ = (float)p16[1];
        p16 += 2;
    }

    // Scale reference
    for (uint32_t k = 0; k < N*N; k++)
        ref_data[k] *= scale_factors[log2N - 7];

    float snr_fft = calculate_SNR_sf(ref_data, fft_f, N*N);
    EXPECT_GT(snr_fft, 0.0f) << "Low FFT SNR";

    // ---- IFFT ----
    qhdsp_hvx_r2difft_ahf(fft_output_buff, N, twiddle1, twiddle2,
                          ifft_output_buff, &recip_scale_factors[log2N - 7]);

    // Expand output
    float complex *ifft_f = (float complex*) malloc(N * N * sizeof(float complex));
    ASSERT_TRUE(ifft_f);

    p16 = (__fp16*) ifft_output_buff;
    pF  = (float*) ifft_f;
    for (uint32_t i = 0; i < N*N; i++)
        *pF++ = (float)*p16++;

    // Reload original float input for SNR
    FILE *fp_in = fopen(input_file_path, "rb");
	if (!fp_in) 
	{
        fp_in = fopen("/usr/qhl_hvx/qhdsp_hvx/fft/test_data/2D_FFT_inputs/fft2D_float_real_test_data_HVX_in256x256.dat", "rb"); //For LE targets
    }	
    ASSERT_TRUE(fp_in);
    float *orig = (float*) input_data_aligned;
    for (uint32_t i = 0; i < N; i++)
    {
        fread(orig, sizeof(float), N, fp_in);
        orig += N;
    }
    fclose(fp_in);

    float snr_ifft = calculate_SNR_sf((float complex*)input_data_aligned,
                                      ifft_f,
                                      N*N/2);
    EXPECT_GT(snr_ifft, 0.0f) << "Low IFFT SNR";

    free(fft_f);
    free(ifft_f);
    cleanup();
}

#else
#include <gtest/gtest.h>
TEST(HalfFloat2DFFT_HVX, NotSupported){ GTEST_SKIP() << "Half-float HVX not supported."; }
#endif

int main(int argc,char**argv){
    ::testing::InitGoogleTest(&argc,argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No scalar kernel supported for qhl_2d_fft_real_ahf\n";
    return 0; }
#endif // RUN_ON_HVX == 1
