/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_fir_aw.c

@brief
    Benchmark for measuring performance of qhdsp_hvx_bkfir_aw function.
    Macro-free version — reports CPC/CPM/USPC/USPM.

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <hexagon_cache.h>
#include "qhl_common.h"

#if (RUN_ON_HVX == 1)
    #include "qhdsp_hvx.h"
#endif

#undef ARR_LEN
#define ARR_LEN 4096

#if (RUN_ON_HVX == 1)
    static range_int32_t ranges0[] =
    {
        { -800000, -10000  },
        { -10000,  -1000   },
        { -1000,    1000   },
        {  1000,    10000  },
        {  10000,   800000 }
    };
#endif

#define MAX_TAPS_SIZE (4096)

static int32_t __attribute__((aligned(128))) input[ARR_LEN + MAX_TAPS_SIZE];
static int32_t __attribute__((aligned(128))) coeffs[ARR_LEN];
static int32_t __attribute__((aligned(128))) output[ARR_LEN];

#define RANGE_CNT0   (sizeof(ranges0)/sizeof(*ranges0))

static int32_t qhl_bkfir_aw(const int32_t *input, const int32_t *coeffs, uint32_t taps, uint32_t length, int32_t *output)
{
    #if (RUN_ON_HVX == 1)
        return qhdsp_hvx_bkfir_aw(input, coeffs, taps, length, output);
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

    printf("Benchmark for qhl_bkfir_aw function:\n");

    #if (RUN_ON_HVX == 1)
        INIT_INPUT_INT32(input, ARR_LEN + MAX_TAPS_SIZE, ranges0, RANGE_CNT0, RAND_MAX)
        INIT_INPUT_INT32(coeffs, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX)
    #endif
    for (uint32_t i = 256; i <= ARR_LEN; i += i)
    {
        for (uint32_t j = 64; j <= i; j += 64)
        {
            double total_cycles = 0.0, total_us = 0.0;

            for (uint32_t k = 0; k < NR_OF_ITERATIONS; ++k)
            {
                //#if (RUN_ON_HVX == 1)
                    hexagon_buffer_cleaninv((uint8_t *)input, (i + j)*sizeof(int32_t));
                //#endif
                measurement_start();
                qhl_bkfir_aw(input, coeffs, j, i, output);
                measurement_finish();
                total_cycles += measurement_get_cycles();
                total_us     += measurement_get_us();
            }

            cpc  = total_cycles / (double)NR_OF_ITERATIONS;
            uspc = total_us     / (double)NR_OF_ITERATIONS;
            cpm  = cpc  / (double)i;
            uspm = uspc / (double)i;

            printf("Benchmark: bench_fir_aw (input=%u taps=%u)\n", i, j);
            printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
            printf("  CPM  (cycles/element) : %10.4f\n", cpm);
            printf("  USPC (us/call)        : %10.6f\n", uspc);
            printf("  USPM (us/element)     : %10.6f\n", uspm);
        }

        printf("\n");
    }

    return 0;
}
