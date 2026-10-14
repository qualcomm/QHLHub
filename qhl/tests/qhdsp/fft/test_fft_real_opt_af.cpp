/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_fft_real_opt_af.cpp

@brief
    Accuracy test for qhdsp_acf_r1dfft_af_opt(scalar)  function

=============================================================================**/
#include <gtest/gtest.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>

#if __hexagon__
#include <stdlib.h>
#include "qhmath.h"
#include "qhcomplex.h"
#else
#include <math.h>
#include <complex.h>
#include <malloc.h>
#endif


#if (RUN_ON_HVX == 1)
#else
#include "test_data/fft_real_test_data.h"
#include "qhdsp_fft_real.h"
#include "qhdsp_ifft_real.h"
#include "qhdsp_common.h"
#include "qhdsp.h"
#include "qhdsp_fft_internal.h"
#endif
#include "qhdsp_test_common.h"

#define SNR_THRESHOLD 60.0

static void qhl_fft_gen_twiddles_real_acf(float complex *twiddle1, float complex *twiddle2, int32_t np, int32_t log2np){
#if (RUN_ON_HVX == 1)
    (void)twiddle1; (void)twiddle2; (void)np; (void)log2np; /* no vector kernel supported */
#else
    qhdsp_fft_gen_twiddles_real_acf(twiddle1, twiddle2, np, log2np);
#endif
}

static void qhl_r1dfft_af_opt(float *x_asm, int32_t nPoints, float *w_asm, float *Wk, float complex *y_asm, float complex *my){
#if (RUN_ON_HVX == 1)
    (void)x_asm; (void)nPoints; (void)w_asm; (void)Wk; (void)y_asm; (void)my; /* no vector kernel supported */
#else
    qhdsp_acf_r1dfft_af_opt(x_asm, nPoints, w_asm, Wk, y_asm, my);
#endif
}

static void qhl_r1difft_acf(const float complex* input, int32_t N, const float complex* Wt1, const float complex* Wt2, float* output){
#if (RUN_ON_HVX == 1)
    (void)input; (void)N; (void)Wt1; (void)Wt2; (void)output; /* no vector kernel supported */
#else
    qhdsp_af_r1difft_acf(input, N, Wt1, Wt2, output);
#endif
}

static void run_accuracy(uint32_t n_points,
                         float *input_ref_f32,
                         float complex *ref_fft_f32)
{
    const int nPoints = (int)n_points;
    const int log2N = (int)qhmath_log2_f((float)n_points);

    /* input aligned to buffer size (real, N floats) */
    float         *input      = (float *)memalign(
                                    (size_t)(nPoints * sizeof(float)),
                                    (size_t)(nPoints * sizeof(float)));
    float complex *twiddle1   = (float complex *)memalign(
                                    sizeof(float complex),
                                    (size_t)(3 * nPoints * sizeof(float complex) / 8));
    float complex *twiddle2   = (float complex *)memalign(
                                    sizeof(float complex),
                                    (size_t)((nPoints / 2) * sizeof(float complex)));
    float complex *ref_fft    = ref_fft_f32;
    float         *ref_ifft   = (float *)memalign(
                                    sizeof(float),
                                    (size_t)(nPoints * sizeof(float)));

#if __hexagon__
    float *twiddle1_new = (float *)memalign(8, (size_t)(3 * nPoints * sizeof(float)));
    float *twiddle2_new = (float *)memalign(8, (size_t)((nPoints / 2) * sizeof(float)));
    /* opt ASM FFT: N/2 complex intermediate, (N+8) complex full output */
    float complex *asm_fft_half = (float complex *)memalign(
                                      sizeof(float complex),
                                      (size_t)((nPoints / 2) * sizeof(float complex)));
    float complex *asm_fft_full = (float complex *)memalign(
                                      sizeof(float complex),
                                      (size_t)((nPoints + 8) * sizeof(float complex)));
    float         *asm_ifft     = (float *)memalign(
                                      sizeof(float),
                                      (size_t)(nPoints * sizeof(float)));
    ASSERT_TRUE(twiddle1_new && twiddle2_new && asm_fft_half && asm_fft_full && asm_ifft);
    /* opt kernel uses its own twiddle layout, distinct from twiddle1/twiddle2 */
#if (RUN_ON_HVX != 1)
    tw_gen(twiddle1_new, nPoints / 2);
    rw_gen(twiddle2_new, nPoints / 2);
#endif
#else
    float *twiddle1_new = NULL;
    float *twiddle2_new = NULL;
#endif

    ASSERT_TRUE(input && twiddle1 && twiddle2 && ref_fft && ref_ifft);

    memcpy(input, input_ref_f32, nPoints * sizeof(float));
    qhl_fft_gen_twiddles_real_acf(twiddle1, twiddle2, nPoints, log2N);
    printf("Accuracy Tests for Real FFT opt (Floating Point), num points: %d\n", nPoints);
    printf("----------------------------------------\n");

    /* C IFFT round-trip: r1difft_f(r1dfft_f(x)) ≈ x */
    printf("IFFT C round-trip:\n");
	#if (RUN_ON_HVX != 1)
    r1difft_f(ref_fft, nPoints, twiddle1, twiddle2, ref_ifft);
    double snr_c = calculate_SNR_sf((const float complex *)input,
                             (const float complex *)ref_ifft, nPoints / 2);
    EXPECT_GT(snr_c, SNR_THRESHOLD)
        << "IFFT C round-trip SNR too low for N=" << nPoints;
    printf("----------------------------------------\n");
	#endif

#if __hexagon__
    /* ASM opt FFT vs C reference */
    printf("FFT ASM opt vs C reference:\n");
    qhl_r1dfft_af_opt(input, nPoints, twiddle1_new, twiddle2_new,
                             asm_fft_half, asm_fft_full);
    double snr_fft = calculate_SNR_sf(ref_fft, asm_fft_full, nPoints);
    EXPECT_GT(snr_fft, SNR_THRESHOLD)
        << "FFT ASM opt SNR too low for N=" << nPoints;
    printf("----------------------------------------\n");

    /* ASM IFFT round-trip: feed ref_fft (aligned) */
    printf("IFFT ASM round-trip:\n");
    qhl_r1difft_acf(ref_fft, nPoints, twiddle1, twiddle2, asm_ifft);
    double snr_ifft = calculate_SNR_sf((const float complex *)input,
                                (const float complex *)asm_ifft, nPoints / 2);
    EXPECT_GT(snr_ifft, SNR_THRESHOLD)
        << "IFFT ASM round-trip SNR too low for N=" << nPoints;
    printf("----------------------------------------\n");

    free(twiddle1_new); free(twiddle2_new);
    free(asm_fft_half); free(asm_fft_full); free(asm_ifft);
#endif

    free(input); free(twiddle1); free(twiddle2);
    free(ref_ifft);
}

TEST(RealFFTOpt_AF, InvalidInputs)
{
    GTEST_SKIP() << "FFT/IFFT functions return void with no null-guard; no invalid input check applicable.";
}

TEST(RealFFTOpt_AF, ValidInputs)
{
    /* N=2 and N=4 not supported by optimized real FFT; start from N=8 */

    const struct { uint32_t n; float *x; float complex *y; } cases[] = {
#if (RUN_ON_HVX != 1)
        {8,    fft_test_x8,    fft_test_y8},
        {16,   fft_test_x16,   fft_test_y16},
        {32,   fft_test_x32,   fft_test_y32},
        {64,   fft_test_x64,   fft_test_y64},
        {128,  fft_test_x128,  fft_test_y128},
        {256,  fft_test_x256,  fft_test_y256},
        {512,  fft_test_x512,  fft_test_y512},
        {1024, fft_test_x1024, fft_test_y1024},
        {2048, fft_test_x2048, fft_test_y2048},
        {4096, fft_test_x4096, fft_test_y4096},
#endif
    };
    const size_t num_cases = sizeof(cases) / sizeof(cases[0]);
    for (size_t i = 0; i < num_cases; ++i)
        run_accuracy(cases[i].n, cases[i].x, cases[i].y);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    #if (RUN_ON_HVX == 1)
        std::cout<<"HVX float not supported on this architecture\n";
		return 0;
    #else
        return RUN_ALL_TESTS();
    #endif
}
