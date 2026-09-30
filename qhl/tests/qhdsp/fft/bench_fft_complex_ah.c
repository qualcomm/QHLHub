/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#if RUN_ON_HVX == 1
/**=============================================================================
Benchmark for FXP COMPLEX 1D FFT - macro-free, reports CPC/CPM/USPC/USPM
=============================================================================*/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include "qhcomplex.h"
#include "qhmath.h"
#include "fft_fxp_complex_test_data_HVX.h"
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

int64_a128_t fft_output_buff[MAX_FFT_WINDOW_SIZE];
int16_a128_t ifft_output_buff[MAX_FFT_WINDOW_SIZE];
char complex *input_data_aligned;
int32_t *twiddles;

char complex* input_test_data_ptrs[] =
{
    fxp_fft_complex_HVX_test_x64,
    fxp_fft_complex_HVX_test_x128,
    fxp_fft_complex_HVX_test_x256,
    fxp_fft_complex_HVX_test_x512,
    fxp_fft_complex_HVX_test_x1024,
    fxp_fft_complex_HVX_test_x2048,
    fxp_fft_complex_HVX_test_x4096
};

static void init(uint32_t n_points, uint32_t log2N, char complex *input)
{
    twiddles = memalign(128, n_points * sizeof(int32_t));
    input_data_aligned = memalign(128, n_points * sizeof(char complex));
    qhdsp_hvx_fft_gen_twiddles_complex_ach(twiddles, n_points, log2N);
    memcpy(input_data_aligned, input, n_points * sizeof(char complex));
}

static void cleanup(void)
{
    free(twiddles);
    free(input_data_aligned);
}

static void bench(const char complex *input_data, uint32_t n_points)
{
    double total_cycles, total_us;
    double cpc, cpm, uspc, uspm;

    // FFT
    total_cycles = 0.0; total_us = 0.0;
    for (uint32_t i = 0; i < NUM_FFT_CALLS; i++)
    {
        hexagon_buffer_cleaninv((uint8_t*)input_data, n_points*sizeof(char complex));
        measurement_start();
        qhdsp_hvx_acw_c1dfft_acub((uint16_t*)input_data_aligned,
                                  n_points,
                                  twiddles,
                                  fft_output_buff);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)n_points;
    uspm = uspc / (double)n_points;
    printf("Benchmark: bench_fft_complex_ah (FFT npoints=%u)\n", n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    // IFFT
    total_cycles = 0.0; total_us = 0.0;
    for (uint32_t i = 0; i < NUM_FFT_CALLS; i++)
    {
        hexagon_buffer_cleaninv((uint8_t*)fft_output_buff, n_points*sizeof(int64_t));
        measurement_start();
        qhdsp_hvx_acub_c1difft_acw(fft_output_buff,
                                   n_points,
                                   twiddles,
                                   ifft_output_buff);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)n_points;
    uspm = uspc / (double)n_points;
    printf("Benchmark: bench_fft_complex_ah (IFFT npoints=%u)\n", n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);
}

int main(void)
{
    uint32_t i=0;

    for (uint32_t fft_window_size = MIN_FFT_WINDOW_SIZE;
         fft_window_size <= MAX_FFT_WINDOW_SIZE;
         fft_window_size *= 2)
    {
        printf("\n======================================\n");
        printf("Benchmark FXP Complex FFT: %u points\n", fft_window_size);
        printf("======================================\n");

        init(fft_window_size, (uint32_t)qhmath_log2_f(fft_window_size),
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
//  bench_fft_complex_ah.c
// @brief
//  Benchmark-only harness for FXP complex 2^N FFT/IFFT.
//  Reports CPC/CPM/USPC/USPM via measurement_*.
//=============================================================================

#include <stdio.h>
#include <stdlib.h>
#if __hexagon__
#include <hexagon_protos.h>
#else
#ifdef __ARM_ACLE
#include <arm_acle.h>
#endif
#include <malloc.h>
#include <stdint.h>
#endif

#if __hexagon__
#include "qhmath.h"
#include "qhcomplex.h"
#include "qhdsp.h"
#else
#include <math.h>
#include <complex.h>
#endif

#include "qhdsp_fft_internal.h"
#include "test_data/fft_fxp_complex_test_data.h"
#include "qhdsp_fft_complex.h"
#include "qhdsp_ifft_complex.h"
#include "qhdsp_common.h"
#include "qhl_common.h"

#undef NR_OF_ITERATIONS

#undef NR_OF_ITERATIONS

#define NR_OF_ITERATIONS 10000

// ---- Globals ----
static int32_t *Input;
static int32_t *Output;
static int32_t *Output_ASM;
static int32_t *Wtwiddles;
static int32_t *IFFT_output;
static int32_t *IFFT_output_ASM;

short complex *inputTestDataPtrs[] =
{
    (short complex *)fxp_fft_complex_test_x2,
    (short complex *)fxp_fft_complex_test_x4,
    (short complex *)fxp_fft_complex_test_x8,
    (short complex *)fxp_fft_complex_test_x16,
    (short complex *)fxp_fft_complex_test_x32,
    (short complex *)fxp_fft_complex_test_x64,
    (short complex *)fxp_fft_complex_test_x128,
    (short complex *)fxp_fft_complex_test_x256,
    (short complex *)fxp_fft_complex_test_x512,
    (short complex *)fxp_fft_complex_test_x1024,
    (short complex *)fxp_fft_complex_test_x2048,
    (short complex *)fxp_fft_complex_test_x4096
};

static void init_inputs_and_twiddles(int nPoints, int log2N)
{
    qhdsp_fft_gen_twiddles_complex_ach(Wtwiddles, nPoints, log2N);
    const int32_t *src = (const int32_t *)inputTestDataPtrs[log2N - 1];
    for (int i = 0; i < nPoints; ++i)
    {
        Input[i] = src[i];
    }
}

static void allocate_aligned_buffers(int nPoints)
{
    Input          = (int32_t *)memalign(nPoints * sizeof(int32_t), nPoints * sizeof(int32_t));
    Output         = (int32_t *)memalign(nPoints * sizeof(int32_t), nPoints * sizeof(int32_t));
    Output_ASM     = (int32_t *)memalign(sizeof(int32_t),             nPoints * sizeof(int32_t));
    Wtwiddles      = (int32_t *)memalign(sizeof(int32_t),             (3 * nPoints * sizeof(int32_t)) / 4);
    IFFT_output    = (int32_t *)memalign(sizeof(int32_t),             nPoints * sizeof(int32_t));
    IFFT_output_ASM= (int32_t *)memalign(sizeof(int32_t),             nPoints * sizeof(int32_t));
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

    printf("\n[BENCH] FXP FFT/IFFT complex ah size: %d\n", nPoints);

#if __hexagon__
    {
        double total_cycles = 0.0, total_us = 0.0;
        for (int k = 0; k < NR_OF_ITERATIONS; ++k) {
            measurement_start();
            qhdsp_c1dfft_ach(Input, nPoints, Wtwiddles, Output_ASM);
            measurement_finish();
            total_cycles += (double)measurement_get_cycles();
            total_us     += (double)measurement_get_us();
        }
        double cpc  = total_cycles / (double)NR_OF_ITERATIONS;
        double uspc = total_us     / (double)NR_OF_ITERATIONS;
        double cpm  = cpc  / (double)nPoints;
        double uspm = uspc / (double)nPoints;
        printf("Benchmark: bench_fft_complex_ah (FFT size=%d)\n", nPoints);
        printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
        printf("  CPM  (cycles/element) : %10.4f\n", cpm);
        printf("  USPC (us/call)        : %10.6f\n", uspc);
        printf("  USPM (us/element)     : %10.6f\n", uspm);
    }
    {
        double total_cycles = 0.0, total_us = 0.0;
        for (int k = 0; k < NR_OF_ITERATIONS; ++k) {
            measurement_start();
            qhdsp_c1difft_ach(Output_ASM, nPoints, Wtwiddles, IFFT_output_ASM);
            measurement_finish();
            total_cycles += (double)measurement_get_cycles();
            total_us     += (double)measurement_get_us();
        }
        double cpc  = total_cycles / (double)NR_OF_ITERATIONS;
        double uspc = total_us     / (double)NR_OF_ITERATIONS;
        double cpm  = cpc  / (double)nPoints;
        double uspm = uspc / (double)nPoints;
        printf("Benchmark: bench_fft_complex_ah (IFFT size=%d)\n", nPoints);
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
    int iWindow = 2;
#if __hexagon__
    performance_high();
#endif
    for(int i=1; i<=12; i++)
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
