#if RUN_ON_HVX == 1
int main() { return 0; }
#else

//=============================================================================
// @file
// test_fft_real_opt_af.cpp
// @brief
// Accuracy-only GoogleTest harness for optimized real 2^N FFT/IFFT (AF).
// Reports SNR only; NO CPC/measurement calls.
//=============================================================================
#include <gtest/gtest.h>
#include <stdio.h>
#include <stdint.h>
#if __hexagon__
  #include <stdlib.h>
  #include "HAP_farf.h"      // per original opt file
  #include "qhmath.h"
  #include "qhcomplex.h"
#else
  #include <math.h>
  #include <complex.h>
  #include <malloc.h>
#endif
#include "qhdsp.h"
#include "qhdsp_fft_internal.h"
#include "test_data/fft_real_test_data.h"   // input/res vectors (real) 
#include "qhdsp_fft_real.h"                 // r1dfft_f prototypes        
#include "qhdsp_ifft_real.h"                // r1difft_f prototypes       
#include "qhdsp_common.h"
#include "qhl_common.h"

// ---- Globals (match original opt file) ----
static float *Input;                         // i/p buffer
static float complex *Output_C;              // CRef FFT output
static float complex *Output_ASM_Complex;    // N/2 complex FFT intermediate (ASM path)
static float complex *Output_ASM;            // final real FFT spectrum (ASM path)
static float *Wtwiddle1_new;                 // special twiddle for fft2x2
static float *Wtwiddle2_new;                 // cosine curve for real<->complex conversion
static float complex *Wtwiddle1;             // twiddles for IFFT (non-optimized)
static float complex *Wtwiddle2;
static float *IFFT_output;
static float *IFFT_output_ASM;

// Test vectors (same ordering as original)
static float* inputTestDataPtrs[] = {
	(float *)fft_test_x8,    (float *)fft_test_x16,   (float *)fft_test_x32,
	(float *)fft_test_x64,   (float *)fft_test_x128,  (float *)fft_test_x256,
	(float *)fft_test_x512,  (float *)fft_test_x1024, (float *)fft_test_x2048,
	(float *)fft_test_x4096
}; // log2N: 3..12 (we’ll index with log2N-1) 

static float complex* resTestDataPtrs[] = {
	(float complex *)fft_test_y8,    (float complex *)fft_test_y16,   (float complex *)fft_test_y32,
	(float complex *)fft_test_y64,   (float complex *)fft_test_y128,  (float complex *)fft_test_y256,
	(float complex *)fft_test_y512,  (float complex *)fft_test_y1024, (float complex *)fft_test_y2048,
	(float complex *)fft_test_y4096
}; // reference FFT spectra for accuracy check 

static void allocate_aligned_buffers(int nPoints)
{
	// Keep sizes/alignments identical to original opt file
	Input              = (float*)         memalign(nPoints*sizeof(float),              nPoints*sizeof(float));
	Output_C           = (float complex*) memalign(sizeof(float complex),              nPoints*sizeof(float complex));
	Output_ASM_Complex = (float complex*) memalign(sizeof(float complex),             (nPoints/2)*sizeof(float complex));
	Output_ASM         = (float complex*) memalign(sizeof(float complex),            (nPoints+8)*sizeof(float complex));
	Wtwiddle1_new      = (float*)         memalign(8,                                  3*nPoints*sizeof(float));    // tw_gen
	Wtwiddle2_new      = (float*)         memalign(8,                                 (nPoints/2)*sizeof(float));  // rw_gen
	Wtwiddle1          = (float complex*) memalign(sizeof(float complex),              (3*nPoints*sizeof(float complex))/8);
	Wtwiddle2          = (float complex*) memalign(sizeof(float complex),             (nPoints/2)*sizeof(float complex));
	IFFT_output        = (float*)         memalign(sizeof(float),                      nPoints*sizeof(float));
	IFFT_output_ASM    = (float*)         memalign(sizeof(float),                      nPoints*sizeof(float));
} // 

static void free_aligned_buffers()
{
	free(Input); free(Output_C); free(Output_ASM); free(Output_ASM_Complex);
	free(Wtwiddle1); free(Wtwiddle2); free(Wtwiddle1_new); free(Wtwiddle2_new);
	free(IFFT_output); free(IFFT_output_ASM);
} // 

static void init_inputs_and_twiddles(int nPoints, int log2N)
{
	// Optimized twiddle tables for real FFT and regular twiddles for IFFT
	tw_gen(Wtwiddle1_new, nPoints/2);          // special twiddles for fft2x2    
	rw_gen(Wtwiddle2_new, nPoints/2);          // cosine curve for conversion    
	qhdsp_fft_gen_twiddles_real_acf(Wtwiddle1, Wtwiddle2, nPoints, log2N); // IFFT twiddles  

	float* src = inputTestDataPtrs[log2N - 3]; // because our table starts at N=8 (log2N=3)
	for (int i = 0; i < nPoints; ++i) 
	{
		Input[i] = src[i]; 
	}
}

static double calculate_SNR(const float complex* REF, const float complex* DUT, int nComplex)
{
	double err = 0.0, sig = 0.0;
	for (int i = 0; i < nComplex; ++i) {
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
	ASSERT_GE(nPoints, 8) << "Real optimized FFT requires N >= 8";
	allocate_aligned_buffers(nPoints);
	init_inputs_and_twiddles(nPoints, log2N);

	printf("Accuracy Tests for Real FFT (Floating Point), num points: %d\n", nPoints);
	printf("----------------------------------------\n");  
	// ---- FFT C (reference) ----
	r1dfft_f(Input, nPoints, Wtwiddle1, Wtwiddle2, Output_C);                            // 
	double SNR = calculate_SNR(resTestDataPtrs[log2N - 3], Output_C, nPoints);
	EXPECT_GT(SNR, 60.0) << "FFT C SNR too low for N=" << nPoints;

#if __hexagon__
	// ---- FFT ASM (optimized) ----
	qhdsp_acf_r1dfft_af_opt(Input, nPoints, Wtwiddle1_new, Wtwiddle2_new,
						  Output_ASM_Complex, Output_ASM);                             // 
	SNR = calculate_SNR(resTestDataPtrs[log2N - 3], Output_ASM, nPoints);
	EXPECT_GT(SNR, 60.0) << "FFT ASM(opt) SNR too low for N=" << nPoints;
#endif

	// ---- IFFT C (reference) ----
	r1difft_f(Output_C, nPoints, Wtwiddle1, Wtwiddle2, IFFT_output);                     // 
	// Compare n real samples as n/2 complex values (layout-compatible)
	SNR = calculate_SNR((const float complex*)Input, (const float complex*)IFFT_output, nPoints/2); // 
	EXPECT_GT(SNR, 60.0) << "IFFT C SNR too low for N=" << nPoints;

#if __hexagon__
	// ---- IFFT ASM (non-optimized path per original) ----
	qhdsp_af_r1difft_acf(Output_C, nPoints, Wtwiddle1, Wtwiddle2, IFFT_output_ASM);      // 
	SNR = calculate_SNR((const float complex*)Input, (const float complex*)IFFT_output_ASM, nPoints/2); // 
	EXPECT_GT(SNR, 60.0) << "IFFT ASM SNR too low for N=" << nPoints;
#endif

	free_aligned_buffers();
}

// ---- One GTest per size (N = 8..4096) ----
TEST(RealFFTAccuracyAF_OPT, N8   ){ run_accuracy_for_size(3); }
TEST(RealFFTAccuracyAF_OPT, N16  ){ run_accuracy_for_size(4); }
TEST(RealFFTAccuracyAF_OPT, N32  ){ run_accuracy_for_size(5); }
TEST(RealFFTAccuracyAF_OPT, N64  ){ run_accuracy_for_size(6); }
TEST(RealFFTAccuracyAF_OPT, N128 ){ run_accuracy_for_size(7); }
TEST(RealFFTAccuracyAF_OPT, N256 ){ run_accuracy_for_size(8); }
TEST(RealFFTAccuracyAF_OPT, N512 ){ run_accuracy_for_size(9); }
TEST(RealFFTAccuracyAF_OPT, N1024){ run_accuracy_for_size(10); }
TEST(RealFFTAccuracyAF_OPT, N2048){ run_accuracy_for_size(11); }
TEST(RealFFTAccuracyAF_OPT, N4096){ run_accuracy_for_size(12); }

int main(int argc, char** argv)
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
