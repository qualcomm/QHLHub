/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
   bench_div_h.c

@brief
    Benchmark for measuring performance of qhmath_div_h function.

    Benchmark measures number of cycles needed for executing qhmath_div_h function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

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

//typedef struct { int16_t lo; int16_t hi; } range_int16_t;

static int16_t a0[ARR_LEN];
static int16_t a1[ARR_LEN];
static int16_t r[ARR_LEN];

range_int16_t ranges[] = {
    {256, 32512}
};

#define RANGE_CNT (sizeof(ranges) / sizeof(range_int16_t))

static int16_t qhl_div_h(int16_t n, int16_t d)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhmath_div_h(n, d);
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
        a0[i] = (int16_t)(ranges[idx].lo + (int16_t)((ranges[idx].hi - ranges[idx].lo) * ((float)rand() / (float)RAND_MAX)));
        a1[i] = (int16_t)(ranges[idx].lo + (int16_t)((ranges[idx].hi - ranges[idx].lo) * ((float)rand() / (float)RAND_MAX)));
    }

    r[0] = qhl_div_h(a0[0], a1[0]);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        for (int j = 0; j < ARR_LEN; ++j)
        {
            r[j] = qhl_div_h(a0[j], a1[j]);
        }
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhl_div_h  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
