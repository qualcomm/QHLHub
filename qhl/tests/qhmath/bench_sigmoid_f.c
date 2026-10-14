/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_sigmoid_f.c

@brief
    Benchmark for measuring performance of qhmath_sigmoid_f function.

    Benchmark measures number of cycles needed for executing qhmath_sigmoid_f function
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

//typedef struct { float lo; float hi; } range_float_t;

range_float_t ranges[] = {
  {-100.0f, -88.0f},
  {-88.0f, -10.0f},
  {-10.0f, -1.0f},
  {-1.0f, 0.0f},
  {0.0f, 1.0f},
  {1.0f, 10.0f},
  {10.0f, 88.0f},
  {88.0f, 100.0f},
};

#define RANGE_CNT (sizeof(ranges) / sizeof(*ranges))

static float a[ARR_LEN];
static float r[ARR_LEN];

static float qhl_sigmoid_f(float x)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhmath_sigmoid_f(x);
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
        a[i] = ranges[idx].lo + (ranges[idx].hi - ranges[idx].lo) * ((float)rand() / (float)RAND_MAX);
    }

    r[0] = qhl_sigmoid_f(a[0]);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        for (int j = 0; j < ARR_LEN; ++j)
        {
            r[j] = qhl_sigmoid_f(a[j]);
        }
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhl_sigmoid_f  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
