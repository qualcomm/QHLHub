/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_lms_ah.c

@brief
    Benchmark for measuring performance of qhdsp_hvx_lms_ah function.
    Macro-free version — reports CPC/CPM/USPC/USPM.

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <hexagon_cache.h>
#include <string.h>
#include "qhl_common.h"
#include "qhblas_test.h"

#if (RUN_ON_HVX == 1)
    #include "qhdsp_hvx.h"
#endif

//#define NR_OF_ITERATIONS 10000

#undef ARR_LEN
#define ARR_LEN 4096

static range_int16_t ranges0[] =
{
    { -1000, -100  },
    { -100,   100  },
    {  100,   1000 }
};

static int16_t input[ARR_LEN];
static int16_t ydes[ARR_LEN];
static int16_t rate = 0x2666;
static int16_t __attribute__((aligned(128))) states[ARR_LEN];
static int16_t __attribute__((aligned(128))) coeffs[ARR_LEN];
static int16_t error[ARR_LEN];
static int16_t output[ARR_LEN];
static int16_t orig_coeffs[ARR_LEN];

#define RANGE_CNT0   (sizeof(ranges0)/sizeof(*ranges0))

static int16_t qhl_lms_ah(int16_t *input, int16_t *ydes, int16_t rate, uint32_t taps, int16_t *states, int16_t *coeffs, int16_t *error, int16_t *output, uint32_t length)
{
    #if (RUN_ON_HVX == 1)
        return qhdsp_hvx_lms_ah(input, ydes, rate, taps, states, coeffs, error, output, length);
    #else
        return 0;
    #endif
}

int main(void)
{
    #if(RUN_ON_HVX != 1)
        printf("Not supported for scalar\n");
        return 0;
    #endif

    double cpc, cpm, uspc, uspm;

    printf("Benchmark for qhl_lms_ah function:\n");

    INIT_INPUT_INT16(input, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX)
    INIT_INPUT_INT16(orig_coeffs, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX)

    for (uint32_t i = 256; i <= ARR_LEN; i += i)
    {
        for (uint32_t j = 64; j <= i; j += j)
        {
            double total_cycles = 0.0, total_us = 0.0;
            memset(states, 0, sizeof(int16_t)*ARR_LEN);
            memcpy(coeffs, orig_coeffs, sizeof(int16_t)*ARR_LEN);

            for (uint32_t k = 0; k < NR_OF_ITERATIONS; ++k)
            {
                //hexagon_buffer_cleaninv((uint8_t *)input, i*sizeof(int16_t));
                measurement_start();
                qhl_lms_ah(input, ydes, rate, j, states,
                            coeffs, error, output, i);
                measurement_finish();
                total_cycles += measurement_get_cycles();
                total_us     += measurement_get_us();
            }

            cpc  = total_cycles / (double)NR_OF_ITERATIONS;
            uspc = total_us     / (double)NR_OF_ITERATIONS;
            cpm  = cpc  / (double)i;
            uspm = uspc / (double)i;

            printf("Benchmark: bench_lms_ah (input=%u taps=%u)\n", i, j);
            printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
            printf("  CPM  (cycles/element) : %10.4f\n", cpm);
            printf("  USPC (us/call)        : %10.6f\n", uspc);
            printf("  USPM (us/element)     : %10.6f\n", uspm);
        }

        printf("\n");
    }

    return 0;
}
