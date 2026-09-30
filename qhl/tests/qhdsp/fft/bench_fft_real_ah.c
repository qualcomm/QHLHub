/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#if RUN_ON_HVX == 1
/**=============================================================================
Benchmark for FXP REAL 1D FFT - macro-free, reports CPC/CPM/USPC/USPM
=============================================================================*/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "qhcomplex.h"
#include "qhmath.h"
#include "fft_fxp_real_test_data_HVX.h"
#include "qhdsp_test_common.h"
#include "qhdsp_hvx.h"
#include "qhdsp_hvx_common.h"
#include "qhl_common.h"

#undef NR_OF_ITERATIONS

#define NR_OF_ITERATIONS 10000
#define MIN_FFT_WINDOW_SIZE 128
#define MAX_FFT_WINDOW_SIZE 8192
#define NUM_FFT_CALLS NR_OF_ITERATIONS

int64_a128_t fft_output_buff[MAX_FFT_WINDOW_SIZE];
uint8_a128_t ifft_output_buff[MAX_FFT_WINDOW_SIZE];
uint8_t *input_data_aligned;
int32_t *twiddle1, *twiddle2;

uint8_t* input_test_data_ptrs[] =
{
    fxp_fft_real_HVX_test_x128,
    fxp_fft_real_HVX_test_x256,
    fxp_fft_real_HVX_test_x512,
    fxp_fft_real_HVX_test_x1024,
    fxp_fft_real_HVX_test_x2048,
    fxp_fft_real_HVX_test_x4096,
    fxp_fft_real_HVX_test_x8192
};

static void init(uint32_t n_points, uint32_t log2N, uint8_t *input)
{
    twiddle1 = memalign(128, n_points*sizeof(int32_t)/2);
    twiddle2 = memalign(128, n_points*sizeof(int32_t)/2);
    input_data_aligned = memalign(128, n_points*sizeof(uint8_t));
    qhdsp_hvx_fft_gen_twiddles_real_ach(twiddle1, twiddle2, n_points, log2N);
    memcpy(input_data_aligned, input, n_points*sizeof(uint8_t));
}

static void cleanup(void)
{
    free(twiddle1);
    free(twiddle2);
    free(input_data_aligned);
}

static void bench(const uint8_t *input_data, uint32_t n_points)
{
    double total_cycles, total_us;
    double cpc, cpm, uspc, uspm;

    // FFT
    total_cycles = 0.0; total_us = 0.0;
    for(uint32_t i=0;i<NUM_FFT_CALLS;i++)
    {
        measurement_start();
        qhdsp_hvx_acw_r1dfft_aub(input_data_aligned,
                                 n_points, twiddle1, twiddle2,
                                 fft_output_buff);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)n_points;
    uspm = uspc / (double)n_points;
    printf("Benchmark: bench_fft_real_ah (FFT npoints=%u)\n", n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    // IFFT
    total_cycles = 0.0; total_us = 0.0;
    for(uint32_t i=0;i<NUM_FFT_CALLS;i++)
    {
        measurement_start();
        qhdsp_hvx_aub_r1difft_acw(fft_output_buff,
                                  n_points,
                                  twiddle1, twiddle2,
                                  ifft_output_buff);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)n_points;
    uspm = uspc / (double)n_points;
    printf("Benchmark: bench_fft_real_ah (IFFT npoints=%u)\n", n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);
}

int main(void)
{
    uint32_t i=0;

    for(uint32_t fft_window_size = MIN_FFT_WINDOW_SIZE;
        fft_window_size <= MAX_FFT_WINDOW_SIZE;
        fft_window_size *= 2)
    {
        printf("\n======================================\n");
        printf("Benchmark FXP REAL FFT: %u points\n", fft_window_size);
        printf("======================================\n");

        init(fft_window_size,
             (uint32_t)qhmath_log2_f(fft_window_size),
             input_test_data_ptrs[i]);

        bench(input_data_aligned, fft_window_size);
        cleanup();
        i++;
    }
    return 0;
}
#else
//=============================================================================
// @file
// bench_fft_real_ah.c
// @brief
// Benchmark-only harness for FXP real 2^N FFT/IFFT.
// Reports CPC/CPM/USPC/USPM via measurement_*.
//=============================================================================
#include <stdio.h>
#include <stdlib.h>
#if __hexagon__
  #include <hexagon_protos.h>
  #include "qhmath.h"
  #include "qhcomplex.h"
  #include "qhdsp.h"
#else
  #ifdef __ARM_ACLE
  #include <arm_acle.h>
  #endif
  #include <malloc.h>
  #include <stdint.h>
  #include <math.h>
#endif
#include "qhdsp_fft_internal.h"
#include "test_data/fft_fxp_real_test_data.h"
#include "qhdsp_fft_real.h"
#include "qhdsp_ifft_real.h"
#include "qhdsp_common.h"
#include "qhl_common.h"

#undef NR_OF_ITERATIONS

#undef NR_OF_ITERATIONS

#define NR_OF_ITERATIONS 10000

// ---- Globals ----
static int16_t*  Input;
static int32_t*  Output;
static int32_t*  Output_ASM;
static int32_t*  Wtwiddle1;
static int32_t*  Wtwiddle2;
static int16_t*  IFFT_output;
static int16_t*  IFFT_output_ASM;

static int16_t* inputTestDataPtrs[] = {
  (int16_t*)fxp_fft_test_x2,   (int16_t*)fxp_fft_test_x4,
  (int16_t*)fxp_fft_test_x8,   (int16_t*)fxp_fft_test_x16,
  (int16_t*)fxp_fft_test_x32,  (int16_t*)fxp_fft_test_x64,
  (int16_t*)fxp_fft_test_x128, (int16_t*)fxp_fft_test_x256,
  (int16_t*)fxp_fft_test_x512, (int16_t*)fxp_fft_test_x1024,
  (int16_t*)fxp_fft_test_x2048,(int16_t*)fxp_fft_test_x4096
};

static void allocate_aligned_buffers(int32_t nPoints) {
  Input          = (int16_t*)  aligned_alloc(nPoints * sizeof(int16_t),      nPoints * sizeof(int16_t));
  Output         = (int32_t*)  aligned_alloc(sizeof(int32_t),                nPoints * sizeof(int32_t));
  Output_ASM     = (int32_t*)  aligned_alloc(sizeof(int32_t),                nPoints * sizeof(int32_t));
  Wtwiddle1      = (int32_t*)  aligned_alloc(sizeof(int32_t), (3 * nPoints * sizeof(int32_t)) / 8);
  Wtwiddle2      = (int32_t*)  aligned_alloc(sizeof(int32_t), (nPoints / 2) * sizeof(int32_t));
  IFFT_output    = (int16_t*)  aligned_alloc(sizeof(int16_t),                nPoints * sizeof(int16_t));
  IFFT_output_ASM= (int16_t*)  aligned_alloc(sizeof(int16_t) * 2,            nPoints * sizeof(int16_t));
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
  qhdsp_fft_gen_twiddles_real_ach(Wtwiddle1, Wtwiddle2, nPoints, log2N);
  const int16_t* src = inputTestDataPtrs[log2N - 1];
  for (int32_t i = 0; i < nPoints; ++i) {
    Input[i] = src[i];
  }
}

static void run_benchmark_for_size(int32_t nPoints, int32_t log2N) {
  allocate_aligned_buffers(nPoints);
  init_inputs_and_twiddles(nPoints, log2N);

  printf("\n[BENCH] FXP Real FFT/IFFT ah size: %d\n", nPoints);

#if __hexagon__
  {
      double total_cycles = 0.0, total_us = 0.0;
      for (int k = 0; k < NR_OF_ITERATIONS; ++k) {
          measurement_start();
          qhdsp_ach_r1dfft_ah(Input, nPoints, Wtwiddle1, Wtwiddle2, Output_ASM);
          measurement_finish();
          total_cycles += (double)measurement_get_cycles();
          total_us     += (double)measurement_get_us();
      }
      double cpc  = total_cycles / (double)NR_OF_ITERATIONS;
      double uspc = total_us     / (double)NR_OF_ITERATIONS;
      double cpm  = cpc  / (double)nPoints;
      double uspm = uspc / (double)nPoints;
      printf("Benchmark: bench_fft_real_ah (FFT size=%d)\n", nPoints);
      printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
      printf("  CPM  (cycles/element) : %10.4f\n", cpm);
      printf("  USPC (us/call)        : %10.6f\n", uspc);
      printf("  USPM (us/element)     : %10.6f\n", uspm);
  }
  {
      double total_cycles = 0.0, total_us = 0.0;
      for (int k = 0; k < NR_OF_ITERATIONS; ++k) {
          measurement_start();
          qhdsp_ah_r1difft_ach(Output_ASM, nPoints, Wtwiddle1, Wtwiddle2, IFFT_output_ASM);
          measurement_finish();
          total_cycles += (double)measurement_get_cycles();
          total_us     += (double)measurement_get_us();
      }
      double cpc  = total_cycles / (double)NR_OF_ITERATIONS;
      double uspc = total_us     / (double)NR_OF_ITERATIONS;
      double cpm  = cpc  / (double)nPoints;
      double uspm = uspc / (double)nPoints;
      printf("Benchmark: bench_fft_real_ah (IFFT size=%d)\n", nPoints);
      printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
      printf("  CPM  (cycles/element) : %10.4f\n", cpm);
      printf("  USPC (us/call)        : %10.6f\n", uspc);
      printf("  USPM (us/element)     : %10.6f\n", uspm);
  }
#endif

  free_aligned_buffers();
}

int main(int argc, char const *argv[]) {
  int32_t nPoints = 2;
#if __hexagon__
  performance_high();
#endif
  for (int32_t i = 1; i <= 12; ++i) {
    run_benchmark_for_size(nPoints, i);
    nPoints <<= 1;
    printf("\n");
  }
#if __hexagon__
  performance_normal();
#endif
  return 0;
}
#endif // RUN_ON_HVX == 1
