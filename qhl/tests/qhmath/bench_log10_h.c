/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_log10_h.c

@brief
    Benchmark for measuring performance of qhmath_log10_h function.

    Benchmark measures number of cycles needed for executing qhmath_log10_h function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

@version
    v1.0.0

@date
    August 14th, 2019

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "qhl_common.h"
#if (RUN_ON_HVX != 1)
	#include "qhmath.h"
#endif

#define ARR_LEN 1024
#define NR_ITERATIONS 10000

//typedef struct { uint16_t lo; uint16_t hi; } range_uint16_t;

uint16_t a[ARR_LEN];
uint16_t r[ARR_LEN];

range_uint16_t ranges[] = {
    {0, 65535},
};

#define RANGE_CNT (sizeof(ranges) / sizeof(range_uint16_t))

static uint16_t qhl_log10_h(uint16_t x)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhmath_log10_h(x);
    #endif
}

int main(int argc, char const *argv[])
{
    #if (RUN_ON_HVX == 1)
        printf("Not supported for vector\n");
        return 0;
    #endif

    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        uint32_t idx = i % RANGE_CNT;
        a[i] = (uint16_t)(ranges[idx].lo + (uint16_t)((ranges[idx].hi - ranges[idx].lo) * ((float)rand() / (float)RAND_MAX)));
    }

    r[0] = qhl_log10_h(a[0]);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        for (int j = 0; j < ARR_LEN; ++j)
        {
            r[j] = qhl_log10_h(a[j]);
        }
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhl_log10_h  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
