/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_hypot_f.c

@brief
    Benchmark for measuring performance of qhmath_hypot_f function.

    Benchmark measures number of cycles needed for executing qhmath_hypot_f function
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

#define MAX_FLT __FLT_MAX__

//typedef struct { float lo; float hi; } range_float_t;

range_float_t ranges_a0[] = {
    { -MAX_FLT,  -0.0f        },
    {  0.0f,      MAX_FLT     },
    {  0.0f,      8.67362e-19 }
};

range_float_t ranges_a1[] = {
    { -MAX_FLT,  -0.0f        },
    {  0.0f,      MAX_FLT     },
    {  0.0f,      8.67362e-19 }
};

#define RANGE_CNT (sizeof(ranges_a0) / sizeof(*ranges_a0))

static float a0[ARR_LEN];
static float a1[ARR_LEN];
static float r[ARR_LEN];

static float qhl_hypot_f(float a, float b)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhmath_hypot_f(a, b);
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
        a0[i] = ranges_a0[idx].lo + (ranges_a0[idx].hi - ranges_a0[idx].lo) * ((float)rand() / (float)RAND_MAX);
        a1[i] = ranges_a1[idx].lo + (ranges_a1[idx].hi - ranges_a1[idx].lo) * ((float)rand() / (float)RAND_MAX);
    }

    r[0] = qhl_hypot_f(a0[0], a1[0]);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        for (int j = 0; j < ARR_LEN; ++j)
        {
            r[j] = qhl_hypot_f(a0[j], a1[j]);
        }
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhl_hypot_f  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
