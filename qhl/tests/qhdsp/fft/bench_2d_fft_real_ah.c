/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#include "qhcomplex.h"
#include "qhmath.h"
#include "qhdsp_test_common.h"
#include "qhl_common.h"

#if (RUN_ON_HVX == 1)
    #include "qhdsp_hvx.h"
    #include "qhdsp_hvx_common.h"
#endif

#undef NR_OF_ITERATIONS

#define NR_OF_ITERATIONS 10000
#define MAX_FFT_WINDOW_SIZE 4096
#define FFT_WINDOW_SIZE 256
#define NUM_FFT_CALLS NR_OF_ITERATIONS

static uint8_t *input_data_aligned = NULL;
static int64_t *fft_output_buff = NULL;
static uint8_t *ifft_output_buff = NULL;
static int32_t *twiddle1 = NULL;
static int32_t *twiddle2 = NULL;

static FILE *fp_in = NULL;

static void qhl_2D_fft_gen_twiddles_real_ach(int32_t *twiddle1, int32_t *twiddle2, uint32_t NP, uint32_t log2NP)
{
    #if (RUN_ON_HVX == 1)
        qhdsp_hvx_2D_fft_gen_twiddles_real_ach(twiddle1, twiddle2, NP, log2NP);
    #else
        return;
    #endif
}

static int32_t qhl_acw_r2dfft_aub(const uint8_t *input, uint32_t N, const int32_t *w1, const int32_t *w2, int64_t *output)
{
    #if (RUN_ON_HVX == 1)
        return qhdsp_hvx_acw_r2dfft_aub(input, N, w1, w2, output);
    #else
        return 0;
    #endif
}

static int32_t qhl_aub_r2difft_acw(const int64_t *input, uint32_t N, const int32_t *w1, const int32_t *w2, uint8_t *output)
{
    #if (RUN_ON_HVX == 1)
        return qhdsp_hvx_aub_r2difft_acw(input, N, w1, w2, output);
    #else
        return 0;
    #endif
}

void init(uint32_t n_points, uint32_t log2N)
{
    input_data_aligned = memalign(128, n_points*n_points*sizeof(uint8_t));
    fft_output_buff    = memalign(128, n_points*n_points*sizeof(int64_t));
    ifft_output_buff   = memalign(128, n_points*n_points*sizeof(uint8_t));
    twiddle1           = memalign(128, n_points*sizeof(int32_t));
    twiddle2           = memalign(128, (n_points*sizeof(int32_t))/2);

#ifndef SIM_RUN
    fp_in = fopen("/vendor/qhl_hvx/qhdsp_hvx/fft/test_data/2D_FFT_inputs/fft2D_fxp_real_test_data_HVX_in256x256.dat", "rb");
    if (!fp_in) {
        fp_in = fopen("/usr/qhl_hvx/qhdsp_hvx/fft/test_data/2D_FFT_inputs/fft2D_fxp_real_test_data_HVX_in256x256.dat", "rb");
    }
#else
    fp_in = fopen("../../tests/qhdsp/fft/test_data/2D_FFT_inputs/fft2D_fxp_real_test_data_HVX_in256x256.dat", "rb");
#endif
    if (!fp_in)
    {

        printf("\nInput file doesn't exist!\n");
        exit(-1);
    }

    uint8_t *pin = input_data_aligned;
    for (uint32_t i = 0; i < n_points; i++) {
        fread(pin, sizeof(uint8_t), n_points, fp_in);
        pin += n_points;
    }
    fclose(fp_in);

    qhl_2D_fft_gen_twiddles_real_ach(twiddle1, twiddle2, n_points, log2N);
}

void bench(const uint8_t *input_data, uint32_t n_points, uint32_t log2N)
{
    double total_cycles, total_us;
    double cpc, cpm, uspc, uspm;

    #if (RUN_ON_HVX == 1)
        hexagon_buffer_cleaninv((uint8_t*)input_data, n_points*n_points*sizeof(uint8_t));
    #endif

    // FFT
    total_cycles = 0.0; total_us = 0.0;
    for(uint32_t i = 0; i < NUM_FFT_CALLS; i++) {
        measurement_start();
        qhl_acw_r2dfft_aub(input_data, n_points, twiddle1, twiddle2, fft_output_buff);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)(n_points * n_points);
    uspm = uspc / (double)(n_points * n_points);
    printf("Benchmark: bench_2d_fft_real_ah (FFT npoints=%u x %u)\n", n_points, n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    // IFFT
    total_cycles = 0.0; total_us = 0.0;
    #if (RUN_ON_HVX == 1)
        hexagon_buffer_cleaninv((uint8_t*)fft_output_buff, n_points*n_points*sizeof(int64_t));
    #endif

    for(uint32_t i = 0; i < NUM_FFT_CALLS; i++) {
        measurement_start();
        qhl_aub_r2difft_acw(fft_output_buff, n_points, twiddle1, twiddle2, ifft_output_buff);
        measurement_finish();
        total_cycles += measurement_get_cycles();
        total_us     += measurement_get_us();
    }
    cpc  = total_cycles / (double)NUM_FFT_CALLS;
    uspc = total_us     / (double)NUM_FFT_CALLS;
    cpm  = cpc  / (double)(n_points * n_points);
    uspm = uspc / (double)(n_points * n_points);
    printf("Benchmark: bench_2d_fft_real_ah (IFFT npoints=%u x %u)\n", n_points, n_points);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);
}

int main()
{
    #if(RUN_ON_HVX != 1)
        printf("Not supported for scalar\n");
        return 0;
    #endif

    printf("\n----------------------------------------\n");
    printf("Benchmark for 2D FFT (FXP real): %u\n", FFT_WINDOW_SIZE);
    printf("----------------------------------------\n");

    const uint32_t log2N = qhmath_log2_f(FFT_WINDOW_SIZE);
    init(FFT_WINDOW_SIZE, log2N);
    bench(input_data_aligned, FFT_WINDOW_SIZE, log2N);

    free(input_data_aligned);
    free(fft_output_buff);
    free(ifft_output_buff);
    free(twiddle1);
    free(twiddle2);

    printf("----------------------------------------\n");
    return 0;
}
