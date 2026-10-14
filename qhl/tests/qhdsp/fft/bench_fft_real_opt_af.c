// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//
//=============================================================================
// @file
// bench_fft_real_opt_af.c
// @brief
// Benchmark-only harness for optimized real 2^N FFT/IFFT (AF).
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
#if (RUN_ON_HVX != 1)
  #include "qhdsp.h"
  #include "qhdsp_fft_real.h"
  #include "qhdsp_ifft_real.h"
  #include "qhdsp_common.h"
  #include "qhdsp_fft_internal.h"
#endif
#include "test_data/fft_real_test_data.h"
#include "qhl_common.h"

#undef NR_OF_ITERATIONS

#define NR_OF_ITERATIONS 10000

// ---- Globals ----
static float *Input;
static float complex *Output_C;
static float complex *Output_ASM_Complex;
static float complex *Output_ASM;
static float *Wtwiddle1_new;
static float *Wtwiddle2_new;
static float complex *Wtwiddle1;
static float complex *Wtwiddle2;
static float *IFFT_output;
static float *IFFT_output_ASM;

#if (RUN_ON_HVX != 1)
  static float* inputTestDataPtrs[] = {
    (float *)fft_test_x8,   (float *)fft_test_x16,  (float *)fft_test_x32,
    (float *)fft_test_x64,  (float *)fft_test_x128, (float *)fft_test_x256,
    (float *)fft_test_x512, (float *)fft_test_x1024,(float *)fft_test_x2048,
    (float *)fft_test_x4096
  };
#endif

typedef void (*fft_asm_opt_fn_t)(float*, int32_t,
                                 float*, float*, float complex*, float complex*);
typedef void (*ifft_fn_t)(const float complex*, int32_t,
                          const float complex*, const float complex*, float*);

static void qhl_acf_r1dfft_af_opt(float *input, int32_t n,
                                   float *wtwiddle1, float *wtwiddle2,
                                   float complex *out_complex, float complex *out)
{
    #if (RUN_ON_HVX == 1)
        return;
    #else
        qhdsp_acf_r1dfft_af_opt(input, n, wtwiddle1, wtwiddle2, out_complex, out);
    #endif
}

static void qhl_af_r1difft_acf(const float complex *input, int32_t n,
                                const float complex *wtwiddle1,
                                const float complex *wtwiddle2,
                                float *output)
{
    #if (RUN_ON_HVX == 1)
        return;
    #else
        qhdsp_af_r1difft_acf(input, n, wtwiddle1, wtwiddle2, output);
    #endif
}

static void allocate_aligned_buffers(int n)
{
  Input               = (float*)         memalign(n*sizeof(float),               n*sizeof(float));
  Output_C            = (float complex*) memalign(sizeof(float complex),         n*sizeof(float complex));
  Output_ASM_Complex  = (float complex*) memalign(sizeof(float complex),        (n/2)*sizeof(float complex));
  Output_ASM          = (float complex*) memalign(sizeof(float complex),        (n+8)*sizeof(float complex));
  Wtwiddle1_new       = (float*)         memalign(8,                             3*n*sizeof(float));
  Wtwiddle2_new       = (float*)         memalign(8,                            (n/2)*sizeof(float));
  Wtwiddle1           = (float complex*) memalign(sizeof(float complex), (3*n*sizeof(float complex))/8);
  Wtwiddle2           = (float complex*) memalign(sizeof(float complex),        (n/2)*sizeof(float complex));
  IFFT_output         = (float*)         memalign(sizeof(float),                 n*sizeof(float));
  IFFT_output_ASM     = (float*)         memalign(sizeof(float),                 n*sizeof(float));
}

static void free_aligned_buffers()
{
  free(Input); free(Output_C); free(Output_ASM); free(Output_ASM_Complex);
  free(Wtwiddle1); free(Wtwiddle2); free(Wtwiddle1_new); free(Wtwiddle2_new);
  free(IFFT_output); free(IFFT_output_ASM);
}

static void init_inputs_and_twiddles(int n, int log2N)
{
  #if (RUN_ON_HVX != 1)
    tw_gen(Wtwiddle1_new, n/2);
    rw_gen(Wtwiddle2_new, n/2);
    qhdsp_fft_gen_twiddles_real_acf(Wtwiddle1, Wtwiddle2, n, log2N);
    float* src = inputTestDataPtrs[log2N - 3];
    for (int i = 0; i < n; ++i) { Input[i] = src[i]; }
  #else
    return;
  #endif
}

static void run_bench_for_size(int n, int log2N)
{
  allocate_aligned_buffers(n);
  init_inputs_and_twiddles(n, log2N);

  printf("\n[BENCH] Real FFT(opt)/IFFT af size: %d\n", n);

#if __hexagon__
  {
      double total_cycles = 0.0, total_us = 0.0;
      for (int k = 0; k < NR_OF_ITERATIONS; ++k) {
          measurement_start();
          qhl_acf_r1dfft_af_opt(Input, n, Wtwiddle1_new, Wtwiddle2_new,
                                 Output_ASM_Complex, Output_ASM);
          measurement_finish();
          total_cycles += (double)measurement_get_cycles();
          total_us     += (double)measurement_get_us();
      }
      double cpc  = total_cycles / (double)NR_OF_ITERATIONS;
      double uspc = total_us     / (double)NR_OF_ITERATIONS;
      double cpm  = cpc  / (double)n;
      double uspm = uspc / (double)n;
      printf("Benchmark: bench_fft_real_opt_af (FFT size=%d)\n", n);
      printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
      printf("  CPM  (cycles/element) : %10.4f\n", cpm);
      printf("  USPC (us/call)        : %10.6f\n", uspc);
      printf("  USPM (us/element)     : %10.6f\n", uspm);
  }
  {
      double total_cycles = 0.0, total_us = 0.0;
      for (int k = 0; k < NR_OF_ITERATIONS; ++k) {
          measurement_start();
          qhl_af_r1difft_acf(Output_C, n, Wtwiddle1, Wtwiddle2, IFFT_output_ASM);
          measurement_finish();
          total_cycles += (double)measurement_get_cycles();
          total_us     += (double)measurement_get_us();
      }
      double cpc  = total_cycles / (double)NR_OF_ITERATIONS;
      double uspc = total_us     / (double)NR_OF_ITERATIONS;
      double cpm  = cpc  / (double)n;
      double uspm = uspc / (double)n;
      printf("Benchmark: bench_fft_real_opt_af (IFFT size=%d)\n", n);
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
    #if (RUN_ON_HVX == 1)
        printf("Not supported for vector\n");
        return 0;
    #endif

#if __hexagon__
  performance_high();
#endif
  for (int log2N = 3; log2N <= 12; ++log2N) {
    const int n = 1 << log2N;
    run_bench_for_size(n, log2N);
    printf("\n");
  }
#if __hexagon__
  performance_normal();
#endif
  return 0;
}
