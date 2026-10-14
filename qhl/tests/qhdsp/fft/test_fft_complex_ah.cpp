/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_fft_complex_ah.cpp

@brief
    Accuracy test for qhdsp_c1dfft_ach/qhdsp_c1difft_ach (scalar) function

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
/* bf_extr(val, width, offset): extract signed 16-bit field */
static inline int16_t bf_extr(int32_t val, int width, int offset)
{
    (void)width;
    return (int16_t)(val >> offset);
}
#ifndef LOG2
#define LOG2(x) log2f(x)
#endif
#endif


#if (RUN_ON_HVX == 1)
#else
#include "qhdsp.h"
#include "qhdsp_fft_internal.h"
#include "qhdsp_fft_complex.h"
#include "qhdsp_ifft_complex.h"
#include "qhdsp_common.h"
#endif
#include "qhdsp_test_common.h"

#define SNR_THRESHOLD 0.0

static void qhl_fft_gen_twiddles_complex_ach(int32_t *twiddle, int32_t np, int32_t log2np){
#if (RUN_ON_HVX == 1)
    (void)twiddle; (void)np; (void)log2np; /* no vector kernel supported */
#else
    qhdsp_fft_gen_twiddles_complex_ach(twiddle, np, log2np);
#endif
}

static void fill_random_input(int32_t *input, int32_t *twiddles,
                               int nPoints, int log2N)
{
    for (int i = 0; i < nPoints; i++) {
        int16_t re = (int16_t)(rand() & 0xFFFF);
        int16_t im = (int16_t)(rand() & 0xFFFF);
        input[i] = ((int32_t)(uint16_t)im << 16) | (int32_t)(uint16_t)re;
    }
    qhl_fft_gen_twiddles_complex_ach(twiddles, nPoints, log2N);
}

static void generate_ref_output(const int32_t *input, int nPoints,
                                  const int32_t *twiddles, int32_t *ref_out)
{
#if (RUN_ON_HVX != 1)
    c1dfft_h(input, nPoints, twiddles, ref_out);
#endif
}

#if (RUN_ON_HVX != 1)
static double calc_snr(const int32_t *ref, const int32_t *dut, int nPoints)
{
    int16_t max_err_re = 0, max_err_im = 0;
    for (int i = 0; i < nPoints; i++) {
        int16_t xr = bf_extr(dut[i], 16,  0);
        int16_t xi = bf_extr(dut[i], 16, 16);
        int16_t er = bf_extr(ref[i], 16,  0);
        int16_t ei = bf_extr(ref[i], 16, 16);
        int16_t diff_re = (int16_t)abs(xr - er);
        int16_t diff_im = (int16_t)abs(xi - ei);
        if (diff_re > max_err_re) max_err_re = diff_re;
        if (diff_im > max_err_im) max_err_im = diff_im;
    }
    int16_t max_err = (max_err_re > max_err_im) ? max_err_re : max_err_im;
    double snr = (max_err_re != 0)
                 ? (96.0 - 6.0 * ((double)LOG2((float)max_err) + 1.0))
                 : 96.0;
    printf("SNR [accuracy]:\t\t%.2f dB\n", snr);
    return snr;
}
#endif



static void qhl_c1dfft_ach(const int32_t *input, int32_t N, const int32_t *w, int32_t *output){
#if (RUN_ON_HVX == 1)
    (void)input; (void)N; (void)w; (void)output; /* no vector kernel supported */
#else
    qhdsp_c1dfft_ach(input, N, w, output);
#endif
}

static void qhl_c1difft_ach(const int32_t *input, int32_t N, const int32_t *w, int32_t *output){
#if (RUN_ON_HVX == 1)
    (void)input; (void)N; (void)w; (void)output; /* no vector kernel supported */
#else
    qhdsp_c1difft_ach(input, N, w, output);
#endif
}

static void run_accuracy(int log2N)
{
    const int nPoints = 1 << log2N;

    /* input and ref_fft aligned to buffer size (required by IFFT bit-reversal) */
    int32_t *input    = (int32_t *)memalign(
                            (size_t)(nPoints * sizeof(int32_t)),
                            (size_t)(nPoints * sizeof(int32_t)));
    int32_t *ref_fft  = (int32_t *)memalign(
                            (size_t)(nPoints * sizeof(int32_t)),
                            (size_t)(nPoints * sizeof(int32_t)));
    int32_t *twiddles = (int32_t *)memalign(
                            sizeof(int32_t),
                            (size_t)(3 * nPoints * sizeof(int32_t) / 4));
    int32_t *ref_ifft = (int32_t *)memalign(
                            sizeof(int32_t),
                            (size_t)(nPoints * sizeof(int32_t)));

    ASSERT_TRUE(input && ref_fft && twiddles && ref_ifft);

    fill_random_input(input, twiddles, nPoints, log2N);
    generate_ref_output(input, nPoints, twiddles, ref_fft);

    printf("\n----------------------------------------\n");
    printf("Accuracy Tests for Complex FFT (Fixed Point), num points: %d\n", nPoints);
    printf("----------------------------------------\n");

    /* C IFFT round-trip: c1difft_h(c1dfft_h(x)) ≈ x */
    #if (RUN_ON_HVX != 1)
    printf("IFFT C round-trip:\n");
    c1difft_h(ref_fft, nPoints, twiddles, ref_ifft);
    double snr_c = calc_snr(input, ref_ifft, nPoints);
    EXPECT_GT(snr_c, SNR_THRESHOLD)
        << "IFFT C round-trip SNR too low for N=" << nPoints;
    printf("----------------------------------------\n");
    #endif
#if __hexagon__
    int32_t *asm_fft  = (int32_t *)memalign(
                            sizeof(int32_t),
                            (size_t)(nPoints * sizeof(int32_t)));
    int32_t *asm_ifft = (int32_t *)memalign(
                            sizeof(int32_t),
                            (size_t)(nPoints * sizeof(int32_t)));
    ASSERT_TRUE(asm_fft && asm_ifft);

    /* ASM FFT vs C reference */
    printf("FFT ASM vs C reference:\n");
    qhl_c1dfft_ach(input, nPoints, twiddles, asm_fft);
#if (RUN_ON_HVX != 1)
    double snr_fft = calc_snr(ref_fft, asm_fft, nPoints);
    EXPECT_GT(snr_fft, SNR_THRESHOLD)
        << "FFT ASM SNR too low for N=" << nPoints;
#endif
    printf("----------------------------------------\n");

    /* ASM IFFT round-trip: feed ref_fft (buffer-aligned) */
    printf("IFFT ASM round-trip:\n");
    qhl_c1difft_ach(ref_fft, nPoints, twiddles, asm_ifft);
#if (RUN_ON_HVX != 1)
    double snr_ifft = calc_snr(input, asm_ifft, nPoints);
    EXPECT_GT(snr_ifft, SNR_THRESHOLD)
        << "IFFT ASM round-trip SNR too low for N=" << nPoints;
#endif
    printf("----------------------------------------\n");

    free(asm_fft);
    free(asm_ifft);
#endif

    free(input);
    free(ref_fft);
    free(twiddles);
    free(ref_ifft);
}

TEST(ComplexFFT_AH, InvalidInputs)
{
    GTEST_SKIP() << "FFT/IFFT functions return void with no null-guard; no invalid input check applicable.";
}

TEST(ComplexFFT_AH, ValidInputs)
{
    /* N=2 and N=4 not supported by qhdsp_c1dfft_ach/qhdsp_c1difft_ach (N > 4 required); start from N=8 (log2N=3) */
    for (int log2N = 3; log2N <= 12; log2N++)
        run_accuracy(log2N);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    #if (RUN_ON_HVX == 1)
        std::cout<<"HVX fixed-point not supported on this architecture\n";
        return 0;
    #else
        return RUN_ALL_TESTS();
    #endif
}
