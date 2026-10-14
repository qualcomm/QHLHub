/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_fft_complex_af.cpp

@brief
    Accuracy test for qhdsp_hvx_c1dfft_af(vector) and 
    qhdsp_c1dfft_acf (scalar) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstring>
#include <stdint.h>

#include "qhcomplex.h"
#include "qhmath.h"
#define SNR_THRESHOLD 60
#if (RUN_ON_HVX == 1)
#include "fft_float_complex_test_data_HVX.h"
#include "qhdsp_hvx.h"
#include "qhdsp_hvx_common.h"
#else
#include "test_data/fft_complex_test_data.h"
#include "qhdsp_fft_complex.h"
#include "qhdsp_ifft_complex.h"
#include "qhdsp.h"
#include "qhdsp_fft_internal.h"
#endif
#include "qhdsp_test_common.h"
#include "qhl_common.h"


static void qhl_c1dfft_af(const float complex *input, uint32_t N, const float complex *w, float complex *output){
#if (RUN_ON_HVX == 1)
    qhdsp_hvx_c1dfft_af(input, N, w, output);
#else
    qhdsp_c1dfft_acf(input, (int32_t)N, w, output);
#endif
}

static void qhl_c1difft_af(const float complex *input, uint32_t N, const float complex *w, float complex *output){
#if (RUN_ON_HVX == 1)
    qhdsp_hvx_c1difft_af(input, N, w, output);
#else
    qhdsp_c1difft_acf(input, (int32_t)N, w, output);
#endif
}

static void qhl_fft_gen_twiddles_complex_acf(float complex *twiddle, uint32_t NP, uint32_t log2NP){
#if (RUN_ON_HVX == 1)
    qhdsp_hvx_fft_gen_twiddles_complex_acf(twiddle, NP, log2NP);
#else
    qhdsp_fft_gen_twiddles_complex_acf(twiddle, NP, log2NP);
#endif
}

static void run_accuracy(uint32_t n_points,
                         const float complex *input_ref,
                         const float complex *fft_ref)
{
    const uint32_t log2N = (uint32_t)qhmath_log2_f((float)n_points);
#if (RUN_ON_HVX == 1)
    float complex *input    = (float complex *)memalign(128, n_points * sizeof(float complex));
    float complex *fft_out  = (float complex *)memalign(128, n_points * sizeof(float complex));
    float complex *ifft_out = (float complex *)memalign(128, n_points * sizeof(float complex));
    float complex *twiddles = (float complex *)memalign(128, n_points * sizeof(float complex));  
#else
    float complex *input = (float complex *)memalign(n_points*sizeof(float complex), n_points*sizeof(float complex));
    float complex *fft_out = (float complex *)memalign(n_points*sizeof(float complex), n_points*sizeof(float complex));   
    float complex *twiddles = (float complex *)memalign(sizeof(float complex), 3*n_points*sizeof(float complex)/4);
    float complex *ifft_out = (float complex *)memalign(sizeof(float complex), n_points*sizeof(float complex));
#endif

    ASSERT_TRUE(input && fft_out && ifft_out && twiddles)<< "memalign failed for n=" << n_points;

    memcpy(input, input_ref, n_points * sizeof(float complex));    
    qhl_fft_gen_twiddles_complex_acf(twiddles, n_points, log2N);

    qhl_c1dfft_af(input, n_points, twiddles, fft_out);
    double snr_fft = calculate_SNR_sf(fft_ref, fft_out, n_points);
    EXPECT_GT(snr_fft, SNR_THRESHOLD) << "Low FFT SNR=" << snr_fft << " dB for n=" << n_points;

    qhl_c1difft_af(fft_out, n_points, twiddles, ifft_out);
    double snr_ifft = calculate_SNR_sf(input, ifft_out, n_points);
    EXPECT_GT(snr_ifft, SNR_THRESHOLD) << "Low IFFT SNR=" << snr_ifft << " dB for n=" << n_points;

    free(input);
    free(fft_out);
    free(ifft_out);
    free(twiddles);
}

TEST(FloatFFTComplexHVX, ValidInputs)
{
    #if (RUN_ON_HVX != 1) 
    const struct { uint32_t n; float complex *x; float complex *y; } cases[] = {
	   {4, fft_complex_test_x4, fft_complex_test_y4 },
	   {8, fft_complex_test_x8, fft_complex_test_y8 },
	   {16, fft_complex_test_x16, fft_complex_test_y16 },
	   {32, fft_complex_test_x32, fft_complex_test_y32 },
	   {64, fft_complex_test_x64, fft_complex_test_y64 },
	   {128, fft_complex_test_x128, fft_complex_test_y128 },
	   {256, fft_complex_test_x256, fft_complex_test_y256 },
	   {512, fft_complex_test_x512, fft_complex_test_y512 },
	   {1024, fft_complex_test_x1024, fft_complex_test_y1024 },
	   {2048, fft_complex_test_x2048, fft_complex_test_y2048 },
	   {4096, fft_complex_test_x4096, fft_complex_test_y4096 },
    };
    #else
    const struct { uint32_t n; float complex *x; float complex *y; } cases[] = {
        {   64, fft_complex_HVX_test_x64,   fft_complex_HVX_test_y64   },
        {  128, fft_complex_HVX_test_x128,  fft_complex_HVX_test_y128  },
        {  256, fft_complex_HVX_test_x256,  fft_complex_HVX_test_y256  },
        {  512, fft_complex_HVX_test_x512,  fft_complex_HVX_test_y512  },
        { 1024, fft_complex_HVX_test_x1024, fft_complex_HVX_test_y1024 },
        { 2048, fft_complex_HVX_test_x2048, fft_complex_HVX_test_y2048 },
        { 4096, fft_complex_HVX_test_x4096, fft_complex_HVX_test_y4096 },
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
