/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#if RUN_ON_HVX == 1
/**=============================================================================
@file
 bench_fft_complex_af.c
@brief
 Benchmark for float point complex 2^N FFT and IFFT - macro-free, reports CPC/CPM/USPC/USPM.
=============================================================================*/
#if __HEXAGON_ARCH__ >= 68
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "qhcomplex.h"
#include "qhmath.h"
#include "fft_float_complex_test_data_HVX.h"
#include "qhdsp_test_common.h"
#include "qhdsp_hvx.h"
#include "qhdsp_hvx_common.h"
#include "qhl_common.h"

#undef NR_OF_ITERATIONS

#undef NR_OF_ITERATIONS

#define NR_OF_ITERATIONS 10000
#define MIN_FFT_WINDOW_SIZE 64
#define MAX_FFT_WINDOW_SIZE 4096
#define NUM_FFT_CALLS NR_OF_ITERATIONS

cfloat_a128_t fft_output_buff[MAX_FFT_WINDOW_SIZE];
cfloat_a128_t ifft_output_buff[MAX_FFT_WINDOW_SIZE];
float complex *input_data_aligned;
float complex *twiddles;

float complex* input_test_data_ptrs[] =
{
    fft_complex_HVX_test_x64,
    fft_complex_HVX_test_x128,
    fft_complex_HVX_test_x256,
    fft_complex_HVX_test_x512,
    fft_complex_HVX_test_x1024,
    fft_complex_HVX_test_x2048,
    fft_complex_HVX_test_x4096
};

static void init(uint32_t n_points, uint32_t log2N, float complex *input)
{
    twiddles = memalign(128, n_points * sizeof(float complex));
    input_data_aligned = memalign(128, n_points * sizeof(float complex));
    qhdsp_hvx_fft_gen_twiddles_complex_acf(twiddles, n_points, log2N);
    memcpy(input_data_aligned, input, n_points * sizeof(float complex));
}

static void cleanup(void)
{
    free(twiddles);
    free(input_data_aligned);
}

static void bench(const float complex *input_data, uint32_t n_points, uint32_t log2N)
{
    double total_cycles, total_us;
    double cpc, cpm, uspc, uspm;
    float complex *out_buff_ptr = fft_output_buff;

    // FFT
    total_cycles = 0.0; total_us = 0.0;
    for (uint32_t i = 0; i < NUM_FFT_CALLS; i++)
    {
        hexagon_buffer_cleaninv((uint8_t *)input_data, n_points * sizeof(float complex));
        measurement_start();
        qhdsp_hvx_c1dfft_af((float complex *)input_data, n_points, twiddles, out_buff_ptr);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)n_points;
    uspm = uspc / (double)n_points;
    printf("Benchmark: bench_fft_complex_af (FFT npoints=%u)\n", n_points);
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
        qhdsp_hvx_c1difft_af(fft_output_buff, n_points, twiddles, ifft_output_buff);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)n_points;
    uspm = uspc / (double)n_points;
    printf("Benchmark: bench_fft_complex_af (IFFT npoints=%u)\n", n_points);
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
        printf("Benchmark for FFT (complex), num points: %lu\n", (unsigned long)fft_window_size);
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
//  bench_fft_complex_af.c
// @brief
//  Benchmark-only harness for complex 2^N FFT/IFFT.
//  Reports CPC/CPM/USPC/USPM via measurement_*.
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
#include "test_data/fft_complex_test_data.h"
#include "qhdsp_fft_complex.h"
#include "qhdsp_ifft_complex.h"
#include "qhdsp_common.h"
#include "qhl_common.h"

#undef NR_OF_ITERATIONS

#undef NR_OF_ITERATIONS

#define NR_OF_ITERATIONS 10000

// ---- Globals ----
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

static void init_inputs_and_twiddles(int nPoints, int log2N)
{
    qhdsp_fft_gen_twiddles_complex_acf(Wtwiddles, nPoints, log2N);
    float complex* src = inputTestDataPtrs[log2N - 1];
    for (int i = 0; i < nPoints; ++i)
    {
        Input[i] = src[i];
    }
}

typedef void (*fft_fn_t)(const float complex*, int32_t,
                         const float complex*, float complex*);

static void allocate_aligned_buffers(int nPoints)
{
  Input            = (float complex*)memalign(nPoints * sizeof(float complex), nPoints * sizeof(float complex));
  Output           = (float complex*)memalign(nPoints * sizeof(float complex), nPoints * sizeof(float complex));
  Output_ASM       = (float complex*)memalign(sizeof(float complex), nPoints * sizeof(float complex));
  Wtwiddles        = (float complex*)memalign(sizeof(float complex), (3 * nPoints * sizeof(float complex)) / 4);
  IFFT_output      = (float complex*)memalign(sizeof(float complex), nPoints * sizeof(float complex));
  IFFT_output_ASM  = (float complex*)memalign(sizeof(float complex), nPoints * sizeof(float complex));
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

static void run_benchmark_for_size(int32_t nPoints, int32_t log2N)
{
    allocate_aligned_buffers(nPoints);
    init_inputs_and_twiddles(nPoints, log2N);

    printf("\n[BENCH] FFT/IFFT complex af size: %d\n", nPoints);

#if __hexagon__
    {
        double total_cycles = 0.0, total_us = 0.0;
        for (int k = 0; k < NR_OF_ITERATIONS; ++k) {
            measurement_start();
            qhdsp_c1dfft_acf(Input, nPoints, Wtwiddles, Output_ASM);
            measurement_finish();
            total_cycles += (double)measurement_get_cycles();
            total_us     += (double)measurement_get_us();
        }
        double cpc  = total_cycles / (double)NR_OF_ITERATIONS;
        double uspc = total_us     / (double)NR_OF_ITERATIONS;
        double cpm  = cpc  / (double)nPoints;
        double uspm = uspc / (double)nPoints;
        printf("Benchmark: bench_fft_complex_af (FFT size=%d)\n", nPoints);
        printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
        printf("  CPM  (cycles/element) : %10.4f\n", cpm);
        printf("  USPC (us/call)        : %10.6f\n", uspc);
        printf("  USPM (us/element)     : %10.6f\n", uspm);
    }
    {
        double total_cycles = 0.0, total_us = 0.0;
        for (int k = 0; k < NR_OF_ITERATIONS; ++k) {
            measurement_start();
            qhdsp_c1difft_acf(Output_ASM, nPoints, Wtwiddles, IFFT_output_ASM);
            measurement_finish();
            total_cycles += (double)measurement_get_cycles();
            total_us     += (double)measurement_get_us();
        }
        double cpc  = total_cycles / (double)NR_OF_ITERATIONS;
        double uspc = total_us     / (double)NR_OF_ITERATIONS;
        double cpm  = cpc  / (double)nPoints;
        double uspm = uspc / (double)nPoints;
        printf("Benchmark: bench_fft_complex_af (IFFT size=%d)\n", nPoints);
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
    int iWindow = 4;
#if __hexagon__
    performance_high();
#endif
    for(int i=2; i<=12; i++)
    {
        run_benchmark_for_size(iWindow, i);
        iWindow *= 2;
        printf("\n");
    }
#if __hexagon__
    performance_normal();
#endif
    return 0;
}
#endif // RUN_ON_HVX == 1
