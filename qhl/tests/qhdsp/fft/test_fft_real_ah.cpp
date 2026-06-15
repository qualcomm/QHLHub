#if RUN_ON_HVX == 1
#if __HEXAGON_ARCH__ >= 68
#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdint.h>

#include "qhcomplex.h"
#include "qhmath.h"
#include "fft_fxp_real_test_data_HVX.h"
#include "qhdsp_test_common.h"
#include "qhdsp_hvx.h"
#include "qhdsp_hvx_common.h"
#include "qhl_common.h"

#define MIN_FFT_WINDOW_SIZE 128
#define MAX_FFT_WINDOW_SIZE 8192

static int64_a128_t fft_output_buff[MAX_FFT_WINDOW_SIZE];
static uint8_a128_t ifft_output_buff[MAX_FFT_WINDOW_SIZE];

static uint8_t *input_data_aligned;
static int32_t *twiddle1, *twiddle2;

static uint8_t* input_test_data_ptrs[] =
{
    fxp_fft_real_HVX_test_x128,
    fxp_fft_real_HVX_test_x256,
    fxp_fft_real_HVX_test_x512,
    fxp_fft_real_HVX_test_x1024,
    fxp_fft_real_HVX_test_x2048,
    fxp_fft_real_HVX_test_x4096,
    fxp_fft_real_HVX_test_x8192
};

static int complex* ref_test_data_ptrs[] =
{
    fxp_fft_real_HVX_test_y128,
    fxp_fft_real_HVX_test_y256,
    fxp_fft_real_HVX_test_y512,
    fxp_fft_real_HVX_test_y1024,
    fxp_fft_real_HVX_test_y2048,
    fxp_fft_real_HVX_test_y4096,
    fxp_fft_real_HVX_test_y8192
};

static void init(uint32_t n_points, uint32_t log2N, uint8_t *input)
{
    twiddle1 = (int32_t*) memalign(128, n_points*sizeof(int32_t)/2);
    twiddle2 = (int32_t*) memalign(128, n_points*sizeof(int32_t)/2);
    input_data_aligned = (uint8_t*) memalign(128, n_points*sizeof(uint8_t));

    ASSERT_TRUE(twiddle1 && twiddle2 && input_data_aligned);

    qhdsp_hvx_fft_gen_twiddles_real_ach(twiddle1, twiddle2, n_points, log2N);
    memcpy(input_data_aligned, input, n_points*sizeof(uint8_t));
}

static void cleanup()
{
    free(twiddle1);
    free(twiddle2);
    free(input_data_aligned);
}

static void run_accuracy(uint32_t n_points, uint8_t *input, int complex *ref)
{
    uint32_t log2N = (uint32_t) qhmath_log2_f(n_points);

    init(n_points, log2N, input);

    // FFT
    qhdsp_hvx_acw_r1dfft_aub(input_data_aligned,
                             n_points, twiddle1, twiddle2,
                             fft_output_buff);

    float snr_fft = calculate_SNR32(ref,
                                    (int complex*)fft_output_buff,
                                    n_points);
    EXPECT_GT(snr_fft, 0.0f);

    // IFFT
    qhdsp_hvx_aub_r1difft_acw(fft_output_buff,
                              n_points,
                              twiddle1, twiddle2,
                              ifft_output_buff);

    float snr_ifft = calculate_SNR8((char complex*)input_data_aligned,
                                    (char complex*)ifft_output_buff,
                                    n_points/2);
    EXPECT_GT(snr_ifft, 0.0f);

    cleanup();
}

TEST(FXPFFTRealHVX, Size128)  { run_accuracy(128,  input_test_data_ptrs[0], ref_test_data_ptrs[0]); }
TEST(FXPFFTRealHVX, Size256)  { run_accuracy(256,  input_test_data_ptrs[1], ref_test_data_ptrs[1]); }
TEST(FXPFFTRealHVX, Size512)  { run_accuracy(512,  input_test_data_ptrs[2], ref_test_data_ptrs[2]); }
TEST(FXPFFTRealHVX, Size1024) { run_accuracy(1024, input_test_data_ptrs[3], ref_test_data_ptrs[3]); }
TEST(FXPFFTRealHVX, Size2048) { run_accuracy(2048, input_test_data_ptrs[4], ref_test_data_ptrs[4]); }
TEST(FXPFFTRealHVX, Size4096) { run_accuracy(4096, input_test_data_ptrs[5], ref_test_data_ptrs[5]); }
TEST(FXPFFTRealHVX, Size8192) { run_accuracy(8192, input_test_data_ptrs[6], ref_test_data_ptrs[6]); }

#else
#include <gtest/gtest.h>
TEST(FXPFFTRealHVX, Unsupported) {
    GTEST_SKIP() << "HVX not supported.";
}
#endif

int main(int argc,char**argv){::testing::InitGoogleTest(&argc,argv);return RUN_ALL_TESTS();}
#else

//=============================================================================
// @file
// test_fft_real_ah.cpp
// @brief
// Accuracy-only GoogleTest harness for real 2^N FFT/IFFT.
// Per-size tests (N=2..4096), SNR checks; NO CPC/measurement calls.
//=============================================================================
#include <gtest/gtest.h>
#include <stdio.h>
#include <stdint.h>

#if __hexagon__
  #include <stdlib.h>
  #include "qhmath.h"
  #include "qhcomplex.h"
  #include "qhdsp.h"
#else
  #include <math.h>
  #include <complex.h>
  #include <malloc.h>
#endif

#include "qhdsp_fft_internal.h"
#include "test_data/fft_fxp_real_test_data.h"
#include "qhdsp_fft_real.h"
#include "qhdsp_ifft_real.h"
#include "qhdsp_common.h"
#include "qhl_common.h"

// ---- Globals (matching original bench semantics) ----
static int16_t*       Input;
static short complex* Output;
static short complex* Output_ASM;
static int32_t*       Wtwiddle1;
static int32_t*       Wtwiddle2;
static int16_t*       IFFT_output;
static int16_t*       IFFT_output_ASM;

// Test data tables (as in the original bench)
static int16_t* inputTestDataPtrs[] = {
  (int16_t*)fxp_fft_test_x2,   (int16_t*)fxp_fft_test_x4,
  (int16_t*)fxp_fft_test_x8,   (int16_t*)fxp_fft_test_x16,
  (int16_t*)fxp_fft_test_x32,  (int16_t*)fxp_fft_test_x64,
  (int16_t*)fxp_fft_test_x128, (int16_t*)fxp_fft_test_x256,
  (int16_t*)fxp_fft_test_x512, (int16_t*)fxp_fft_test_x1024,
  (int16_t*)fxp_fft_test_x2048,(int16_t*)fxp_fft_test_x4096
};

static short complex* resTestDataPtrs[] = {
  (short complex*)fxp_fft_test_y2,   (short complex*)fxp_fft_test_y4,
  (short complex*)fxp_fft_test_y8,   (short complex*)fxp_fft_test_y16,
  (short complex*)fxp_fft_test_y32,  (short complex*)fxp_fft_test_y64,
  (short complex*)fxp_fft_test_y128, (short complex*)fxp_fft_test_y256,
  (short complex*)fxp_fft_test_y512, (short complex*)fxp_fft_test_y1024,
  (short complex*)fxp_fft_test_y2048,(short complex*)fxp_fft_test_y4096
};

// Allocation helpers (aligned like original)
static void allocate_aligned_buffers(int32_t nPoints) {
  Input            = (int16_t*)      memalign(nPoints * sizeof(int16_t),       nPoints * sizeof(int16_t));
  Output           = (short complex*) memalign(nPoints * sizeof(short complex), nPoints * sizeof(short complex));
  Output_ASM       = (short complex*) memalign(sizeof(short complex),           nPoints * sizeof(short complex));
  Wtwiddle1        = (int32_t*)       memalign(sizeof(int32_t),                 (3 * nPoints * sizeof(int32_t)) / 8);
  Wtwiddle2        = (int32_t*)       memalign(sizeof(int32_t),                 (nPoints / 2) * sizeof(int32_t));
  IFFT_output      = (int16_t*)       memalign(sizeof(int16_t),                 nPoints * sizeof(int16_t));
  IFFT_output_ASM  = (int16_t*)       memalign(sizeof(int16_t) * 2,             nPoints * sizeof(int16_t));
}

static void free_aligned_buffers() {
  free(Input);
  free(Output);
  free(Output_ASM);
  free(Wtwiddle1);
  free(Wtwiddle2);
  free(IFFT_output);
  free(IFFT_output_ASM);
}

static void init_inputs_and_twiddles(int32_t nPoints, int32_t log2N) {
  // Generate twiddles and copy input
  qhdsp_fft_gen_twiddles_real_ach(Wtwiddle1, Wtwiddle2, nPoints, log2N);
  const int16_t* src = inputTestDataPtrs[log2N - 1];
  for (int32_t i = 0; i < nPoints; ++i) {
    Input[i] = src[i];
  }
}

// Return SNR (dB) using max-error heuristic (6 dB/bit)
static double calculate_SNR(short complex* REF, short complex* DUT, int32_t nPoints) {
  short xr, xi, er, ei;
  short max_err_re = 0, max_err_im = 0;
  for (int32_t i = 0; i < nPoints; ++i) {
    xr = bf_extr(DUT[i], 16,  0);
    xi = bf_extr(DUT[i], 16, 16);
    er = bf_extr(REF[i], 16,  0);
    ei = bf_extr(REF[i], 16, 16);
    if (abs(xr - er) > max_err_re) max_err_re = abs(xr - er);
    if (abs(xi - ei) > max_err_im) max_err_im = abs(xi - ei);
  }
  short max_err = (max_err_re > max_err_im) ? max_err_re : max_err_im;
  double snr = (max_err_re != 0) ? (96.0 - 6.0 * ((LOG2((float)max_err)) + 1.0)) : 96.0;
  printf("SNR [accuracy]:\t\t%.2f dB\n", snr);
  return snr;
}

// Run accuracy for one FFT size (C then ASM; FFT then IFFT)
static void run_accuracy_for_size(int32_t log2N) {
  const int32_t nPoints = 1 << log2N;
  allocate_aligned_buffers(nPoints);
  init_inputs_and_twiddles(nPoints, log2N);

  printf("\n----------------------------------------\n");
  printf("Accuracy Tests for Real FFT, num points: %d\n", nPoints);
  printf("----------------------------------------\n");

  // FFT C
  printf("FFT C:\n");
  r1dfft_h(Input, nPoints, Wtwiddle1, Wtwiddle2, (int32_t *)Output);
  double SNR = calculate_SNR(resTestDataPtrs[log2N - 1], Output, nPoints);
  EXPECT_GT(SNR, 0.0) << "FFT C SNR too low for N=" << nPoints;
  printf("----------------------------------------\n");

#if __hexagon__
  // FFT ASM
  printf("FFT ASM:\n");
  qhdsp_ach_r1dfft_ah(Input, nPoints, Wtwiddle1, Wtwiddle2, (int32_t *)Output_ASM);
  SNR = calculate_SNR(resTestDataPtrs[log2N - 1], Output_ASM, nPoints);
  EXPECT_GT(SNR, 0.0) << "FFT ASM SNR too low for N=" << nPoints;
  printf("----------------------------------------\n");
#endif

  printf("\n----------------------------------------\n");
  printf("Accuracy Tests for Real IFFT, num points: %d\n", nPoints);
  printf("----------------------------------------\n");

  // IFFT C
  printf("IFFT C:\n");
  r1difft_h((int32_t *)Output, nPoints, Wtwiddle1, Wtwiddle2, IFFT_output);
  // Treat real input/output as nPoints/2 complex values for SNR check
  SNR = calculate_SNR((short complex*)Input, (short complex*)IFFT_output, nPoints / 2);
  EXPECT_GT(SNR, 0.0) << "IFFT C SNR too low for N=" << nPoints;
  printf("----------------------------------------\n");

#if __hexagon__
  // IFFT ASM
  printf("IFFT ASM:\n");
  qhdsp_ah_r1difft_ach((int32_t *)Output, nPoints, Wtwiddle1, Wtwiddle2, IFFT_output_ASM);
  SNR = calculate_SNR((short complex*)Input, (short complex*)IFFT_output_ASM, nPoints / 2);
  EXPECT_GT(SNR, 0.0) << "IFFT ASM SNR too low for N=" << nPoints;
  printf("----------------------------------------\n");
#endif

  free_aligned_buffers();
}

// ---- Separate test cases per FFT size ----
TEST(RealFFTAccuracyTests, N2)    { run_accuracy_for_size(1);  }
TEST(RealFFTAccuracyTests, N4)    { run_accuracy_for_size(2);  }
TEST(RealFFTAccuracyTests, N8)    { run_accuracy_for_size(3);  }
TEST(RealFFTAccuracyTests, N16)   { run_accuracy_for_size(4);  }
TEST(RealFFTAccuracyTests, N32)   { run_accuracy_for_size(5);  }
TEST(RealFFTAccuracyTests, N64)   { run_accuracy_for_size(6);  }
TEST(RealFFTAccuracyTests, N128)  { run_accuracy_for_size(7);  }
TEST(RealFFTAccuracyTests, N256)  { run_accuracy_for_size(8);  }
TEST(RealFFTAccuracyTests, N512)  { run_accuracy_for_size(9);  }
TEST(RealFFTAccuracyTests, N1024) { run_accuracy_for_size(10); }
TEST(RealFFTAccuracyTests, N2048) { run_accuracy_for_size(11); }
TEST(RealFFTAccuracyTests, N4096) { run_accuracy_for_size(12); }

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
   return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
