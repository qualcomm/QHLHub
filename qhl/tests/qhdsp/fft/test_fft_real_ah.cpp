/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_fft_real_ah.cpp

@brief
    Accuracy test for qhdsp_ach_r1dfft_ah/qhdsp_ah_r1difft_ach (scalar) function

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
#include "qhdsp_fft_real.h"
#include "qhdsp_ifft_real.h"
#include "qhdsp_common.h"
#endif
#include "qhdsp_test_common.h"

#define SNR_THRESHOLD 0.0

static void qhl_fft_gen_twiddles_real_ach(int32_t *twiddle1, int32_t *twiddle2, int32_t np, int32_t log2np){
#if (RUN_ON_HVX == 1)
    (void)twiddle1; (void)twiddle2; (void)np; (void)log2np; /* no vector kernel supported */
#else
    qhdsp_fft_gen_twiddles_real_ach(twiddle1, twiddle2, np, log2np);
#endif
}

static void fill_random_input(int16_t *input, int32_t *twiddle1,
                               int32_t *twiddle2, int nPoints, int log2N)
{
    for (int i = 0; i < nPoints; i++)
        input[i] = (int16_t)(rand() & 0xFFFF);
    qhl_fft_gen_twiddles_real_ach(twiddle1, twiddle2, nPoints, log2N);
}

static void generate_ref_output(const int16_t *input, int nPoints,
                                  const int32_t *twiddle1, const int32_t *twiddle2,
                                  int32_t *ref_out)
{
#if (RUN_ON_HVX != 1)
    r1dfft_h(input, nPoints, twiddle1, twiddle2, ref_out);
#endif
}

#if (RUN_ON_HVX != 1)
static double calc_snr(const short complex *ref, const short complex *dut,
                        int nPoints)
{
    int16_t max_err_re = 0, max_err_im = 0;
    for (int i = 0; i < nPoints; i++) {
        int16_t xr = bf_extr((int32_t)dut[i], 16,  0);
        int16_t xi = bf_extr((int32_t)dut[i], 16, 16);
        int16_t er = bf_extr((int32_t)ref[i], 16,  0);
        int16_t ei = bf_extr((int32_t)ref[i], 16, 16);
        int16_t dr = (int16_t)abs(xr - er);
        int16_t di = (int16_t)abs(xi - ei);
        if (dr > max_err_re) max_err_re = dr;
        if (di > max_err_im) max_err_im = di;
    }
    int16_t max_err = (max_err_re > max_err_im) ? max_err_re : max_err_im;
    double snr = (max_err_re != 0)
                 ? (96.0 - 6.0 * ((double)LOG2((float)max_err) + 1.0))
                 : 96.0;
    printf("SNR [accuracy]:\t\t%.2f dB\n", snr);
    return snr;
}
#endif



static void qhl_r1dfft_ah(const int16_t *input, int32_t N, const int32_t *Wt1, const int32_t *Wt2, int32_t *output){
#if (RUN_ON_HVX == 1)
    (void)input; (void)N; (void)Wt1; (void)Wt2; (void)output; /* no vector kernel supported */
#else
    qhdsp_ach_r1dfft_ah(input, N, Wt1, Wt2, output);
#endif
}

static void qhl_r1difft_ach(const int32_t *input, int32_t N, const int32_t *Wt1, const int32_t *Wt2, int16_t *output){
#if (RUN_ON_HVX == 1)
    (void)input; (void)N; (void)Wt1; (void)Wt2; (void)output; /* no vector kernel supported */
#else
    qhdsp_ah_r1difft_ach(input, N, Wt1, Wt2, output);
#endif
}

static void run_accuracy(int log2N)
{
    const int nPoints = 1 << log2N;

    /* input and ref_fft aligned to buffer size (required by IFFT bit-reversal) */
    int16_t       *input    = (int16_t *)memalign(
                                  (size_t)(nPoints * sizeof(int16_t)),
                                  (size_t)(nPoints * sizeof(int16_t)));
    short complex *ref_fft  = (short complex *)memalign(
                                  (size_t)(nPoints * sizeof(short complex)),
                                  (size_t)(nPoints * sizeof(short complex)));
    int32_t       *twiddle1 = (int32_t *)memalign(
                                  sizeof(int32_t),
                                  (size_t)(3 * nPoints * sizeof(int32_t) / 8));
    int32_t       *twiddle2 = (int32_t *)memalign(
                                  sizeof(int32_t),
                                  (size_t)((nPoints / 2) * sizeof(int32_t)));
    int16_t       *ref_ifft = (int16_t *)memalign(
                                  sizeof(int16_t),
                                  (size_t)(nPoints * sizeof(int16_t)));

    ASSERT_TRUE(input && ref_fft && twiddle1 && twiddle2 && ref_ifft);

    fill_random_input(input, twiddle1, twiddle2, nPoints, log2N);
    generate_ref_output(input, nPoints, twiddle1, twiddle2, (int32_t *)ref_fft);

    printf("\n----------------------------------------\n");
    printf("Accuracy Tests for Real FFT (Fixed Point), num points: %d\n", nPoints);
    printf("----------------------------------------\n");

    /* C IFFT round-trip: r1difft_h(r1dfft_h(x)) ≈ x */
    #if (RUN_ON_HVX != 1)
    printf("IFFT C round-trip:\n");
    r1difft_h((int32_t *)ref_fft, nPoints, twiddle1, twiddle2, ref_ifft);
    double snr_c = calc_snr((const short complex *)input,
                             (const short complex *)ref_ifft, nPoints / 2);
    EXPECT_GT(snr_c, SNR_THRESHOLD)
        << "IFFT C round-trip SNR too low for N=" << nPoints;
    printf("----------------------------------------\n");
    #endif
#if __hexagon__
    short complex *asm_fft  = (short complex *)memalign(
                                  sizeof(short complex),
                                  (size_t)(nPoints * sizeof(short complex)));
    int16_t       *asm_ifft = (int16_t *)memalign(
                                  sizeof(int16_t) * 2,
                                  (size_t)(nPoints * sizeof(int16_t)));
    ASSERT_TRUE(asm_fft && asm_ifft);

    /* ASM FFT vs C reference */
    printf("FFT ASM vs C reference:\n");
    qhl_r1dfft_ah(input, nPoints, twiddle1, twiddle2, (int32_t *)asm_fft);
#if (RUN_ON_HVX != 1)
    double snr_fft = calc_snr(ref_fft, asm_fft, nPoints);
    EXPECT_GT(snr_fft, SNR_THRESHOLD)
        << "FFT ASM SNR too low for N=" << nPoints;
#endif
    printf("----------------------------------------\n");

    /* ASM IFFT round-trip: feed ref_fft (buffer-aligned) */
    printf("IFFT ASM round-trip:\n");
    qhl_r1difft_ach((int32_t *)ref_fft, nPoints, twiddle1, twiddle2, asm_ifft);
#if (RUN_ON_HVX != 1)
    double snr_ifft = calc_snr((const short complex *)input,
                                (const short complex *)asm_ifft, nPoints / 2);
    EXPECT_GT(snr_ifft, SNR_THRESHOLD)
        << "IFFT ASM round-trip SNR too low for N=" << nPoints;
#endif
    printf("----------------------------------------\n");

    free(asm_fft);
    free(asm_ifft);
#endif

    free(input);
    free(ref_fft);
    free(twiddle1);
    free(twiddle2);
    free(ref_ifft);
}

TEST(RealFFT_AH, InvalidInputs)
{
    GTEST_SKIP() << "FFT/IFFT functions return void with no null-guard; no invalid input check applicable.";
}

TEST(RealFFT_AH, ValidInputs)
{
    /* qhdsp_ach_r1dfft_ah/qhdsp_ah_r1difft_ach require N > 8; start from N=16 (log2N=4) */
    for (int log2N = 4; log2N <= 12; log2N++)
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
