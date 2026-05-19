
//=============================================================================
// @file
//  test_fft_complex_af.cpp
// @brief
//  Accuracy-only GoogleTest harness for complex 2^N FFT/IFFT with
//  one test case per FFT size for cleaner debugging.
//  Reports SNR only; NO CPC/measurement calls.
//=============================================================================

#include <gtest/gtest.h>
#include <stdio.h>
#include <stdint.h>

#if __hexagon__
#include <stdlib.h>
#include "qhmath.h"
#include "qhcomplex.h"
#else
#include <math.h>
#include <complex.h>
#include <malloc.h>
#endif

#include "qhdsp.h"
#include "qhdsp_fft_internal.h"
#include "test_data/fft_complex_test_data.h"
#include "qhdsp_fft_complex.h"
#include "qhdsp_ifft_complex.h"
#include "qhdsp_common.h"
#include "qhl_common.h"

// ---- Globals (mirroring original semantics) ----
static float complex *Input;
static float complex *Output;
static float complex *Output_ASM;
static float complex *Wtwiddles;
static float complex *IFFT_output;
static float complex *IFFT_output_ASM;

static float complex* inputTestDataPtrs[] = {
  (float complex*)fft_complex_test_x2,
  (float complex*)fft_complex_test_x4,
  (float complex*)fft_complex_test_x8,
  (float complex*)fft_complex_test_x16,
  (float complex*)fft_complex_test_x32,
  (float complex*)fft_complex_test_x64,
  (float complex*)fft_complex_test_x128,
  (float complex*)fft_complex_test_x256,
  (float complex*)fft_complex_test_x512,
  (float complex*)fft_complex_test_x1024,
  (float complex*)fft_complex_test_x2048,
  (float complex*)fft_complex_test_x4096
};

static float complex* resTestDataPtrs[] = {
  (float complex*)fft_complex_test_y2,
  (float complex*)fft_complex_test_y4,
  (float complex*)fft_complex_test_y8,
  (float complex*)fft_complex_test_y16,
  (float complex*)fft_complex_test_y32,
  (float complex*)fft_complex_test_y64,
  (float complex*)fft_complex_test_y128,
  (float complex*)fft_complex_test_y256,
  (float complex*)fft_complex_test_y512,
  (float complex*)fft_complex_test_y1024,
  (float complex*)fft_complex_test_y2048,
  (float complex*)fft_complex_test_y4096
};

static void allocate_aligned_buffers(int nPoints)
{
    // void *memalign(size_t alignment, size_t size);
    Input = (float complex*)memalign(nPoints*sizeof(float complex), nPoints*sizeof(float complex));
    Output = (float complex*)memalign(nPoints*sizeof(float complex), nPoints*sizeof(float complex));        // has to be aligned to buffer size because of IFFT brev                                                                                            // (reusing this buffer as IFFT input buffer)
    Output_ASM = (float complex*)memalign(sizeof(float complex), nPoints*sizeof(float complex));
    Wtwiddles = (float complex*)memalign(sizeof(float complex), 3*nPoints*sizeof(float complex)/4);
    IFFT_output = (float complex*)memalign(sizeof(float complex), nPoints*sizeof(float complex));
    IFFT_output_ASM = (float complex*)memalign(sizeof(float complex), nPoints*sizeof(float complex));
}

static void free_aligned_buffers()
{
  free(Input);
  free(Output);
  free(Output_ASM);
  free(Wtwiddles);
  free(IFFT_output);
  free(IFFT_output_ASM);
}

static void init_inputs_and_twiddles(int nPoints, int log2N)
{
	// Generate twiddles and copy input
	qhdsp_fft_gen_twiddles_complex_acf(Wtwiddles, nPoints, log2N);
	float complex* src = inputTestDataPtrs[log2N - 1];
	for (int i = 0; i < nPoints; ++i) 
	{
		Input[i] = src[i]; 
	}
}

static double calculate_SNR(float complex* REF, float complex* DUT, int nPoints)
{
  double err = 0.0, sig = 0.0;
  for (int i = 0; i < nPoints; ++i) {
    double xr = creal_f(DUT[i]);
    double xi = cimag_f(DUT[i]);
    double er = creal_f(REF[i]);
    double ei = cimag_f(REF[i]);
    sig += er*er + ei*ei;
    er -= xr; ei -= xi;
    err += er*er + ei*ei;
  }
  double snr = (err > 0.0) ? (10.0 * LOG10(sig / err)) : INFINITY;
  printf("SNR [accuracy]:\t\t%.2f dB\n", snr);
  return snr;
}

// Helper to run accuracy for one size (C then ASM, FFT then IFFT)
static void run_accuracy_for_size(int log2N)
{
	const int nPoints = 1 << log2N;
	double SNR;
	allocate_aligned_buffers(nPoints);
	init_inputs_and_twiddles(nPoints, log2N);

    printf("\n----------------------------------------\n");
    printf("Accuracy Tests for Complex FFT (Floating Point), num points: %d\n", nPoints);
    printf("----------------------------------------\n");

    // -----------------------------------------------
    // FFT C
    printf("FFT C:\n");
	c1dfft_f(Input, nPoints, Wtwiddles, Output);
    SNR = calculate_SNR(resTestDataPtrs[log2N-1], Output, nPoints);
    EXPECT_GT(SNR, 60.0) << "FFT C SNR too low for N=" << nPoints;
	printf("----------------------------------------\n");
    // -----------------------------------------------
#if __hexagon__
    // -----------------------------------------------
    // FFT ASM
    printf("FFT ASM:\n");
	qhdsp_c1dfft_acf(Input, nPoints, Wtwiddles, Output_ASM);
    SNR = calculate_SNR(resTestDataPtrs[log2N-1], Output_ASM, nPoints);
    EXPECT_GT(SNR, 60.0) << "FFT ASM SNR too low for N=" << nPoints;
	printf("----------------------------------------\n");
    // -----------------------------------------------
#endif

    printf("\n----------------------------------------\n");
    printf("Accuracy tests for Complex IFFT (Floating Point), num points: %d\n", nPoints);
    printf("----------------------------------------\n");

    // -----------------------------------------------
    // IFFT C
    printf("IFFT C:\n");
	c1difft_f(Output, nPoints, Wtwiddles, IFFT_output);
    SNR = calculate_SNR(Input, IFFT_output, nPoints);
    EXPECT_GT(SNR, 60.0) << "IFFT C SNR too low for N=" << nPoints;
    printf("----------------------------------------\n");
    // -----------------------------------------------
#if __hexagon__
    // -----------------------------------------------
    // IFFT asm
    printf("IFFT ASM:\n");
	qhdsp_c1difft_acf(Output, nPoints, Wtwiddles, IFFT_output_ASM);
    SNR = calculate_SNR(Input, IFFT_output_ASM, nPoints);
    EXPECT_GT(SNR, 60.0) << "IFFT ASM SNR too low for N=" << nPoints;
    printf("----------------------------------------\n");
    // -----------------------------------------------
#endif

  free_aligned_buffers();
}

// ---- Separate test cases per FFT size ----
//TEST(ComplexFFTAccuracyTests, N2)    { run_accuracy_for_size(1); }
TEST(ComplexFFTAccuracyTests, N4)    { run_accuracy_for_size(2); }
TEST(ComplexFFTAccuracyTests, N8)    { run_accuracy_for_size(3); }
TEST(ComplexFFTAccuracyTests, N16)   { run_accuracy_for_size(4); }
TEST(ComplexFFTAccuracyTests, N32)   { run_accuracy_for_size(5); }
TEST(ComplexFFTAccuracyTests, N64)   { run_accuracy_for_size(6); }
TEST(ComplexFFTAccuracyTests, N128)  { run_accuracy_for_size(7); }
TEST(ComplexFFTAccuracyTests, N256)  { run_accuracy_for_size(8); }
TEST(ComplexFFTAccuracyTests, N512)  { run_accuracy_for_size(9); }
TEST(ComplexFFTAccuracyTests, N1024) { run_accuracy_for_size(10); }
TEST(ComplexFFTAccuracyTests, N2048) { run_accuracy_for_size(11); }
TEST(ComplexFFTAccuracyTests, N4096) { run_accuracy_for_size(12); }

int main(int argc, char** argv)
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
