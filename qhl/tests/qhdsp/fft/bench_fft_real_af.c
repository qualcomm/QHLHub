/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#if RUN_ON_HVX == 1
/**=============================================================================
@file
 bench_fft_real_af.c
@brief
 Benchmark for float point real 2^N FFT and IFFT - macro-free, reports CPC/CPM/USPC/USPM.
=============================================================================*/
#if __HEXAGON_ARCH__ >= 68
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "qhcomplex.h"
#include "qhmath.h"
#include "fft_float_real_test_data_HVX.h"
#include "qhdsp_test_common.h"
#include "qhdsp_hvx.h"
#include "qhdsp_hvx_common.h"
#include "qhl_common.h"

#undef NR_OF_ITERATIONS

#undef NR_OF_ITERATIONS

#define NR_OF_ITERATIONS 10000
#define MIN_FFT_WINDOW_SIZE 128
#define MAX_FFT_WINDOW_SIZE 8192
#define NUM_FFT_CALLS NR_OF_ITERATIONS

cfloat_a128_t fft_output_buff[MAX_FFT_WINDOW_SIZE];
float_a128_t  ifft_output_buff[MAX_FFT_WINDOW_SIZE];
float *input_data_aligned;
float complex *twiddle1, *twiddle2;

float *input_test_data_ptrs[] =
{
    fft_HVX_test_x128,
    fft_HVX_test_x256,
    fft_HVX_test_x512,
    fft_HVX_test_x1024,
    fft_HVX_test_x2048,
    fft_HVX_test_x4096,
    fft_HVX_test_x8192
};

static void init(uint32_t n_points, uint32_t log2N, float *input)
{
    twiddle1 = memalign(128, n_points * sizeof(float complex) / 2);
    twiddle2 = memalign(128, n_points * sizeof(float complex) / 2);
    input_data_aligned = memalign(128, n_points * sizeof(float));
    qhdsp_hvx_fft_gen_twiddles_real_acf(twiddle1, twiddle2, n_points, log2N);
    memcpy(input_data_aligned, input, n_points * sizeof(float));
}

static void cleanup(void)
{
    free(twiddle1);
    free(twiddle2);
    free(input_data_aligned);
}

static void bench(const float *input_data, uint32_t n_points, uint32_t log2N)
{
    double total_cycles, total_us;
    double cpc, cpm, uspc, uspm;
    float complex *out_buff_ptr = fft_output_buff;

    // FFT
    total_cycles = 0.0; total_us = 0.0;
    for (uint32_t i = 0; i < NUM_FFT_CALLS; i++)
    {
        hexagon_buffer_cleaninv((uint8_t *)input_data, n_points * sizeof(float));
        measurement_start();
        qhdsp_hvx_r1dfft_af((float *)input_data, n_points, twiddle1, twiddle2, out_buff_ptr);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)n_points;
    uspm = uspc / (double)n_points;
    printf("Benchmark: bench_fft_real_af (FFT npoints=%u)\n", n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    // IFFT
    total_cycles = 0.0; total_us = 0.0;
    for (uint32_t i = 0; i < NUM_FFT_CALLS; i++)
    {
        hexagon_buffer_cleaninv((uint8_t *)fft_output_buff, n_points * sizeof(float complex));
        measurement_start();
        qhdsp_hvx_r1difft_af(fft_output_buff, n_points, twiddle1, twiddle2, ifft_output_buff);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)n_points;
    uspm = uspc / (double)n_points;
    printf("Benchmark: bench_fft_real_af (IFFT npoints=%u)\n", n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);
}

int main(int argc, char const *argv[])
{
    uint32_t i = 0;
    for (uint32_t fft_window_size = MIN_FFT_WINDOW_SIZE;
         fft_window_size <= MAX_FFT_WINDOW_SIZE;
         fft_window_size *= 2)
    {
        printf("\n----------------------------------------\n");
        printf("Benchmark for FFT (real), num points: %lu\n", (unsigned long)fft_window_size);
        printf("----------------------------------------\n");

        init(fft_window_size, (uint32_t)qhmath_log2_f(fft_window_size), input_test_data_ptrs[i]);
        bench(input_data_aligned, fft_window_size, (uint32_t)qhmath_log2_f(fft_window_size));
        cleanup();

        printf("----------------------------------------\n");
        i++;
    }
    return 0;
}
#else /* __HEXAGON_ARCH__ >= 68 */
#include <stdio.h>
int main(void)
{
    printf("HVX float is not supported for this architecture.\n");
    return 0;
}
#endif /* __HEXAGON_ARCH__ >= 68 */
#else
//=============================================================================
// @file
// bench_fft_real_af.c
// @brief
// Benchmark-only harness for real 2^N FFT/IFFT.
// Reports CPC/CPM/USPC/USPM via measurement_*.
//=============================================================================
#include <stdio.h>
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

#undef NR_OF_ITERATIONS

#undef NR_OF_ITERATIONS

#define NR_OF_ITERATIONS 10000

// ---- Globals ----
static float *Input;
static float complex *Output;
static float complex *Output_ASM;
static float complex *Wtwiddle1;
static float complex *Wtwiddle2;
static float *IFFT_output;
static float *IFFT_output_ASM;

static float* inputTestDataPtrs[] = {
  (float *)fft_test_x2,    (float *)fft_test_x4,    (float *)fft_test_x8,
  (float *)fft_test_x16,   (float *)fft_test_x32,   (float *)fft_test_x64,
  (float *)fft_test_x128,  (float *)fft_test_x256,  (float *)fft_test_x512,
  (float *)fft_test_x1024, (float *)fft_test_x2048, (float *)fft_test_x4096
};

typedef void (*fft_fn_t)(const float*, int32_t,
                         const float complex*, const float complex*, float complex*);
typedef void (*ifft_fn_t)(const float complex*, int32_t,
                          const float complex*, const float complex*, float*);

static void allocate_aligned_buffers(int nPoints)
{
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
  qhdsp_fft_gen_twiddles_real_acf(Wtwiddle1, Wtwiddle2, nPoints, log2N);
  float* src = inputTestDataPtrs[log2N - 1];
  for (int i = 0; i < nPoints; ++i) { Input[i] = src[i]; }
}

static void run_benchmark_for_size(int nPoints, int log2N)
{
  allocate_aligned_buffers(nPoints);
  init_inputs_and_twiddles(nPoints, log2N);

  printf("\n[BENCH] Real FFT/IFFT af size: %d\n", nPoints);

#if __hexagon__
  {
      double total_cycles = 0.0, total_us = 0.0;
      for (int k = 0; k < NR_OF_ITERATIONS; ++k) {
          measurement_start();
          qhdsp_acf_r1dfft_af(Input, nPoints, Wtwiddle1, Wtwiddle2, Output_ASM);
          measurement_finish();
          total_cycles += (double)measurement_get_cycles();
          total_us     += (double)measurement_get_us();
      }
      double cpc  = total_cycles / (double)NR_OF_ITERATIONS;
      double uspc = total_us     / (double)NR_OF_ITERATIONS;
      double cpm  = cpc  / (double)nPoints;
      double uspm = uspc / (double)nPoints;
      printf("Benchmark: bench_fft_real_af (FFT size=%d)\n", nPoints);
      printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
      printf("  CPM  (cycles/element) : %10.4f\n", cpm);
      printf("  USPC (us/call)        : %10.6f\n", uspc);
      printf("  USPM (us/element)     : %10.6f\n", uspm);
  }
  {
      double total_cycles = 0.0, total_us = 0.0;
      for (int k = 0; k < NR_OF_ITERATIONS; ++k) {
          measurement_start();
          qhdsp_af_r1difft_acf(Output_ASM, nPoints, Wtwiddle1, Wtwiddle2, IFFT_output_ASM);
          measurement_finish();
          total_cycles += (double)measurement_get_cycles();
          total_us     += (double)measurement_get_us();
      }
      double cpc  = total_cycles / (double)NR_OF_ITERATIONS;
      double uspc = total_us     / (double)NR_OF_ITERATIONS;
      double cpm  = cpc  / (double)nPoints;
      double uspm = uspc / (double)nPoints;
      printf("Benchmark: bench_fft_real_af (IFFT size=%d)\n", nPoints);
      printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
      printf("  CPM  (cycles/element) : %10.4f\n", cpm);
      printf("  USPC (us/call)        : %10.6f\n", uspc);
      printf("  USPM (us/element)     : %10.6f\n", uspm);
  }
#endif

  free_aligned_buffers();
}

int main(int argc, char const *argv[])
{
#if __hexagon__
  performance_high();
#endif
  for (int i = 3, n = 8; i <= 12; ++i, n <<= 1)
  {
    run_benchmark_for_size(n, i);
    printf("\n");
  }
#if __hexagon__
  performance_normal();
#endif
  return 0;
}
#endif // RUN_ON_HVX == 1
