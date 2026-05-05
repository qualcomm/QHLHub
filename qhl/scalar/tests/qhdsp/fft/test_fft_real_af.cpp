
//=============================================================================
// @file
// test_fft_real_af.cpp
// @brief
// Accuracy-only GoogleTest harness for real 2^N FFT/IFFT.
// Reports SNR only; NO CPC/measurement calls.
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
#include "test_data/fft_real_test_data.h"     
#include "qhdsp_fft_real.h"                   
#include "qhdsp_ifft_real.h"                  
#include "qhdsp_common.h"
#include "qhl_common.h"

/* Added for dummy PR */


// ---- Globals (types match original combined file) ----
static float *Input;
static float complex *Output;
static float complex *Output_ASM;
static float complex *Wtwiddle1;
static float complex *Wtwiddle2;
static float *IFFT_output;
static float *IFFT_output_ASM;

// Test data pointers per size (provided by the header)
static float* inputTestDataPtrs[] = {
  (float *)fft_test_x2,    (float *)fft_test_x4,    (float *)fft_test_x8,
  (float *)fft_test_x16,   (float *)fft_test_x32,   (float *)fft_test_x64,
  (float *)fft_test_x128,  (float *)fft_test_x256,  (float *)fft_test_x512,
  (float *)fft_test_x1024, (float *)fft_test_x2048, (float *)fft_test_x4096
}; 

static float complex* resTestDataPtrs[] = {
  (float complex *)fft_test_y2,    (float complex *)fft_test_y4,    (float complex *)fft_test_y8,
  (float complex *)fft_test_y16,   (float complex *)fft_test_y32,   (float complex *)fft_test_y64,
  (float complex *)fft_test_y128,  (float complex *)fft_test_y256,  (float complex *)fft_test_y512,
  (float complex *)fft_test_y1024, (float complex *)fft_test_y2048, (float complex *)fft_test_y4096
}; 

static void allocate_aligned_buffers(int nPoints)
{
  // Use the same alignment sizes as the original file
  Input           = (float*)         memalign(nPoints*sizeof(float), nPoints*sizeof(float));
  Output          = (float complex*) memalign(sizeof(float complex),  nPoints*sizeof(float complex));
  Output_ASM      = (float complex*) memalign(sizeof(float complex),  nPoints*sizeof(float complex));
  Wtwiddle1       = (float complex*) memalign(sizeof(float complex),  (3*nPoints*sizeof(float complex))/8);
  Wtwiddle2       = (float complex*) memalign(sizeof(float complex),  (nPoints/2)*sizeof(float complex));
  IFFT_output     = (float*)         memalign(sizeof(float),          nPoints*sizeof(float));
  IFFT_output_ASM = (float*)         memalign(sizeof(float),          nPoints*sizeof(float));
}

static void free_aligned_buffers()
{
  free(Input); free(Output); free(Output_ASM);
  free(Wtwiddle1); free(Wtwiddle2);
  free(IFFT_output); free(IFFT_output_ASM);
}

static void init_inputs_and_twiddles(int nPoints, int log2N)
{
  // Generate twiddles and copy input
  qhdsp_fft_gen_twiddles_real_acf(Wtwiddle1, Wtwiddle2, nPoints, log2N);
  float* src = inputTestDataPtrs[log2N - 1];
  for (int i = 0; i < nPoints; ++i) { Input[i] = src[i]; }
}

static double calculate_SNR(const float complex* REF, const float complex* DUT, int nPointsComplex)
{
  double err = 0.0, sig = 0.0;
  for (int i = 0; i < nPointsComplex; ++i) {
    double xr = creal_f(DUT[i]), xi = cimag_f(DUT[i]);
    double er = creal_f(REF[i]), ei = cimag_f(REF[i]);
    sig += er*er + ei*ei;
    er -= xr; ei -= xi;
    err += er*er + ei*ei;
  }
  double SNR = (err > 0.0) ? (10.0 * LOG10(sig / err)) : INFINITY; // LOG10 macro provided in common headers
  printf("SNR [accuracy]:\t\t%.2f dB\n", SNR);
  return SNR;
}

static void run_accuracy_for_size(int log2N)
{
	const int nPoints = 1 << log2N;
	allocate_aligned_buffers(nPoints);
	init_inputs_and_twiddles(nPoints, log2N);
	
	printf("Accuracy Tests for Real FFT (Floating Point), num points: %d\n", nPoints);
	printf("----------------------------------------\n");  
	// ---- FFT C ----
	r1dfft_f(Input, nPoints, Wtwiddle1, Wtwiddle2, Output);                
	double SNR = calculate_SNR(resTestDataPtrs[log2N - 1], Output, nPoints);
	EXPECT_GT(SNR, 60.0) << "FFT C SNR too low for N=" << nPoints;

#if __hexagon__
	// ---- FFT ASM ----
	qhdsp_acf_r1dfft_af(Input, nPoints, Wtwiddle1, Wtwiddle2, Output_ASM);
	SNR = calculate_SNR(resTestDataPtrs[log2N - 1], Output_ASM, nPoints);
	EXPECT_GT(SNR, 60.0) << "FFT ASM SNR too low for N=" << nPoints;
#endif

	// ---- IFFT C ----
	r1difft_f(Output, nPoints, Wtwiddle1, Wtwiddle2, IFFT_output);         
	// Real IFFT comparison: treat n real samples as n/2 complex samples (layout-compatible)
	SNR = calculate_SNR((const float complex*)Input, (const float complex*)IFFT_output, nPoints/2);
	EXPECT_GT(SNR, 60.0) << "IFFT C SNR too low for N=" << nPoints;

#if __hexagon__
	// ---- IFFT ASM ----
	qhdsp_af_r1difft_acf(Output, nPoints, Wtwiddle1, Wtwiddle2, IFFT_output_ASM);
	SNR = calculate_SNR((const float complex*)Input, (const float complex*)IFFT_output_ASM, nPoints/2);
	EXPECT_GT(SNR, 60.0) << "IFFT ASM SNR too low for N=" << nPoints;
#endif

	free_aligned_buffers();
	
	printf("----------------------------------------\n");
}

// ---- Separate GTests per size (2..4096) ----
TEST(RealFFTAccuracyAF, N2   ){ run_accuracy_for_size(1); }
TEST(RealFFTAccuracyAF, N4   ){ run_accuracy_for_size(2); }
TEST(RealFFTAccuracyAF, N8   ){ run_accuracy_for_size(3); }
TEST(RealFFTAccuracyAF, N16  ){ run_accuracy_for_size(4); }
TEST(RealFFTAccuracyAF, N32  ){ run_accuracy_for_size(5); }
TEST(RealFFTAccuracyAF, N64  ){ run_accuracy_for_size(6); }
TEST(RealFFTAccuracyAF, N128 ){ run_accuracy_for_size(7); }
TEST(RealFFTAccuracyAF, N256 ){ run_accuracy_for_size(8); }
TEST(RealFFTAccuracyAF, N512 ){ run_accuracy_for_size(9); }
TEST(RealFFTAccuracyAF, N1024){ run_accuracy_for_size(10); }
TEST(RealFFTAccuracyAF, N2048){ run_accuracy_for_size(11); }
TEST(RealFFTAccuracyAF, N4096){ run_accuracy_for_size(12); }

int main(int argc, char** argv)
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
