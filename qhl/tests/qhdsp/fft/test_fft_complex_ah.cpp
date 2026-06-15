#if RUN_ON_HVX == 1
#if __HEXAGON_ARCH__ >= 68
#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdint.h>

#include "qhcomplex.h"
#include "qhmath.h"
#include "fft_fxp_complex_test_data_HVX.h"
#include "qhdsp_test_common.h"
#include "qhdsp_hvx.h"
#include "qhdsp_hvx_common.h"
#include "qhl_common.h"

#define MIN_FFT_WINDOW_SIZE 64
#define MAX_FFT_WINDOW_SIZE 4096

static int64_a128_t fft_output_buff[MAX_FFT_WINDOW_SIZE];
static int16_a128_t ifft_output_buff[MAX_FFT_WINDOW_SIZE];

static char complex *input_data_aligned;
static int32_t *twiddles;

static char complex* input_test_data_ptrs[] =
{
    fxp_fft_complex_HVX_test_x64,
    fxp_fft_complex_HVX_test_x128,
    fxp_fft_complex_HVX_test_x256,
    fxp_fft_complex_HVX_test_x512,
    fxp_fft_complex_HVX_test_x1024,
    fxp_fft_complex_HVX_test_x2048,
    fxp_fft_complex_HVX_test_x4096
};

static int complex* ref_test_data_ptrs[] =
{
    fxp_fft_complex_HVX_test_y64,
    fxp_fft_complex_HVX_test_y128,
    fxp_fft_complex_HVX_test_y256,
    fxp_fft_complex_HVX_test_y512,
    fxp_fft_complex_HVX_test_y1024,
    fxp_fft_complex_HVX_test_y2048,
    fxp_fft_complex_HVX_test_y4096
};

static void init(uint32_t n_points, uint32_t log2N, char complex *input)
{
    twiddles = (int32_t*) memalign(128, n_points * sizeof(int32_t));
    input_data_aligned = (char complex*) memalign(128, n_points * sizeof(char complex));

    ASSERT_TRUE(twiddles && input_data_aligned);

    qhdsp_hvx_fft_gen_twiddles_complex_ach(twiddles, n_points, log2N);
    memcpy(input_data_aligned, input, n_points * sizeof(char complex));
}

static void cleanup()
{
    free(twiddles);
    free(input_data_aligned);
}

static void run_accuracy(uint32_t n_points, char complex *input, int complex *ref)
{
    uint32_t log2N = (uint32_t) qhmath_log2_f(n_points);

    init(n_points, log2N, input);

    int64_t *out_buff_ptr = fft_output_buff;

    // FFT
    qhdsp_hvx_acw_c1dfft_acub((uint16_t*)input_data_aligned,
                              n_points,
                              twiddles,
                              out_buff_ptr);

    float snr_fft = calculate_SNR32(ref,
                        (int complex*)fft_output_buff,
                        n_points);
    EXPECT_GT(snr_fft, 0.0f);

    // IFFT
    qhdsp_hvx_acub_c1difft_acw(fft_output_buff,
                               n_points,
                               twiddles,
                               ifft_output_buff);

    float snr_ifft = calculate_SNR8(input_data_aligned,
                        (char complex*)ifft_output_buff,
                        n_points);
    EXPECT_GT(snr_ifft, 0.0f);

    cleanup();
}

// One GTest per FFT size
TEST(FXPFFTComplexHVX, Size64)   { run_accuracy(64,   input_test_data_ptrs[0], ref_test_data_ptrs[0]); }
TEST(FXPFFTComplexHVX, Size128)  { run_accuracy(128,  input_test_data_ptrs[1], ref_test_data_ptrs[1]); }
TEST(FXPFFTComplexHVX, Size256)  { run_accuracy(256,  input_test_data_ptrs[2], ref_test_data_ptrs[2]); }
TEST(FXPFFTComplexHVX, Size512)  { run_accuracy(512,  input_test_data_ptrs[3], ref_test_data_ptrs[3]); }
TEST(FXPFFTComplexHVX, Size1024) { run_accuracy(1024, input_test_data_ptrs[4], ref_test_data_ptrs[4]); }
TEST(FXPFFTComplexHVX, Size2048) { run_accuracy(2048, input_test_data_ptrs[5], ref_test_data_ptrs[5]); }
TEST(FXPFFTComplexHVX, Size4096) { run_accuracy(4096, input_test_data_ptrs[6], ref_test_data_ptrs[6]); }

#else
#include <gtest/gtest.h>
TEST(FXPFFTComplexHVX, Unsupported) {
    GTEST_SKIP() << "HVX not supported on this architecture.";
}
#endif

int main(int argc,char**argv){::testing::InitGoogleTest(&argc,argv);return RUN_ALL_TESTS();}
#else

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
#include "test_data/fft_fxp_complex_test_data.h"
#include "qhdsp_fft_complex.h"
#include "qhdsp_ifft_complex.h"
#include "qhdsp_common.h"
#include "qhl_common.h"

// ---- Globals (mirroring original semantics) ----
static int32_t *Input;
static int32_t *Output;
static int32_t *Output_ASM;
static int32_t *Wtwiddles;
static int32_t *IFFT_output;
static int32_t *IFFT_output_ASM;

static int32_t* inputTestDataPtrs[] = {
  (int32_t*)fxp_fft_complex_test_x2,
  (int32_t*)fxp_fft_complex_test_x4,
  (int32_t*)fxp_fft_complex_test_x8,
  (int32_t*)fxp_fft_complex_test_x16,
  (int32_t*)fxp_fft_complex_test_x32,
  (int32_t*)fxp_fft_complex_test_x64,
  (int32_t*)fxp_fft_complex_test_x128,
  (int32_t*)fxp_fft_complex_test_x256,
  (int32_t*)fxp_fft_complex_test_x512,
  (int32_t*)fxp_fft_complex_test_x1024,
  (int32_t*)fxp_fft_complex_test_x2048,
  (int32_t*)fxp_fft_complex_test_x4096
};

static int32_t* resTestDataPtrs[] = {
  (int32_t*)fxp_fft_complex_test_y2,
  (int32_t*)fxp_fft_complex_test_y4,
  (int32_t*)fxp_fft_complex_test_y8,
  (int32_t*)fxp_fft_complex_test_y16,
  (int32_t*)fxp_fft_complex_test_y32,
  (int32_t*)fxp_fft_complex_test_y64,
  (int32_t*)fxp_fft_complex_test_y128,
  (int32_t*)fxp_fft_complex_test_y256,
  (int32_t*)fxp_fft_complex_test_y512,
  (int32_t*)fxp_fft_complex_test_y1024,
  (int32_t*)fxp_fft_complex_test_y2048,
  (int32_t*)fxp_fft_complex_test_y4096
};

static void allocate_aligned_buffers(int nPoints)
{
    // void *memalign(size_t alignment, size_t size);
    Input = (int32_t *)memalign(nPoints*sizeof(int32_t), nPoints*sizeof(int32_t));
    Output = (int32_t *)memalign(nPoints*sizeof(int32_t), nPoints*sizeof(int32_t));        // has to be aligned to buffer size because of IFFT brev                                                                                            // (reusing this buffer as IFFT input buffer)
    Output_ASM = (int32_t *)memalign(sizeof(int32_t), nPoints*sizeof(int32_t));
    Wtwiddles = (int32_t *)memalign(sizeof(int32_t), 3*nPoints*sizeof(int32_t)/4);
    IFFT_output = (int32_t *)memalign(sizeof(int32_t), nPoints*sizeof(int32_t));
    IFFT_output_ASM = (int32_t *)memalign(sizeof(int32_t), nPoints*sizeof(int32_t));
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
	qhdsp_fft_gen_twiddles_complex_ach(Wtwiddles, nPoints, log2N);
	int32_t* src = inputTestDataPtrs[log2N - 1];
	for (int i = 0; i < nPoints; ++i) 
	{
		Input[i] = src[i]; 
	}
}

double calculate_SNR(int32_t* REF, int32_t* DUT, int32_t nPoints)
{
    short xr, xi;
    short er, ei;

    double snr;
    short max_err;
    short max_err_re = 0;
    short max_err_im = 0;

    for(int32_t i=0; i<nPoints; i++)
    {
        xr = bf_extr(DUT[i],16,0);     // get real part of DUT
        xi = bf_extr(DUT[i],16,16);    // get imag part of DUT
        er = bf_extr(REF[i],16,0);     // get real part of REF
        ei = bf_extr(REF[i],16,16);    // get imag part of REF

        if(abs(xr-er) > max_err_re)
        {
            max_err_re = abs(xr-er);
        }

        if(abs(xi-ei) > max_err_im)
        {
            max_err_im = abs(xi-ei);
        }
    }

    max_err = max_err_im;
    if(max_err_re > max_err)
    {
        max_err = max_err_re;
    }

    if(max_err_re!=0)    // avoid log2(zero)
    {
        snr = ((float)96.0f - 6*((LOG2((float)max_err))+1));
    }
    else
    {
        snr = 96.0f;       // max for 16-bit fixed-point (6dB rule)
    }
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
    printf("Accuracy Tests for Complex FFT (Fixed Point), num points: %d\n", nPoints);
    printf("----------------------------------------\n");

    // -----------------------------------------------
    // FFT C
    printf("FFT C:\n");
	c1dfft_h(Input, nPoints, Wtwiddles, Output);
    SNR = calculate_SNR(resTestDataPtrs[log2N-1], Output, nPoints);
    EXPECT_GT(SNR, 0.0) << "FFT C SNR too low for N=" << nPoints;
	printf("----------------------------------------\n");
    // -----------------------------------------------
#if __hexagon__
    // -----------------------------------------------
    // FFT ASM
    printf("FFT ASM:\n");
	qhdsp_c1dfft_ach(Input, nPoints, Wtwiddles, Output_ASM);
    SNR = calculate_SNR(resTestDataPtrs[log2N-1], Output_ASM, nPoints);
    EXPECT_GT(SNR, 0.0) << "FFT ASM SNR too low for N=" << nPoints;
	printf("----------------------------------------\n");
    // -----------------------------------------------
#endif

    printf("\n----------------------------------------\n");
    printf("Accuracy tests for Complex IFFT (Floating Point), num points: %d\n", nPoints);
    printf("----------------------------------------\n");

    // -----------------------------------------------
    // IFFT C
    printf("IFFT C:\n");
	c1difft_h(Output, nPoints, Wtwiddles, IFFT_output);
    SNR = calculate_SNR(Input, IFFT_output, nPoints);
    EXPECT_GT(SNR, 0.0) << "IFFT C SNR too low for N=" << nPoints;
    printf("----------------------------------------\n");
    // -----------------------------------------------
#if __hexagon__
    // -----------------------------------------------
    // IFFT asm
    printf("IFFT ASM:\n");
	qhdsp_c1difft_ach(Output, nPoints, Wtwiddles, IFFT_output_ASM);
    SNR = calculate_SNR(Input, IFFT_output_ASM, nPoints);
    EXPECT_GT(SNR, 0.0) << "IFFT ASM SNR too low for N=" << nPoints;
    printf("----------------------------------------\n");
    // -----------------------------------------------
#endif

  free_aligned_buffers();
}

// ---- Separate test cases per FFT size ----
TEST(ComplexFFTAccuracyTests, N2)    { run_accuracy_for_size(1); }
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
#endif // RUN_ON_HVX == 1
