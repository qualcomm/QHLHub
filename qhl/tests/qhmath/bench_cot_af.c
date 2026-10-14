/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_cot_af.c

@brief
    Benchmark for measuring performance of qhmath_cot_af function.

    Benchmark measures number of cycles needed for executing qhmath_cot_af function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#if (RUN_ON_HVX != 1)
	#include "qhmath.h"
#endif
#include "qhl_common.h"

#if (RUN_ON_HVX == 1)
	#define float_a8_t __attribute__ ((__aligned__(8))) float      /**< 8-byte aligned float */
#endif

#define ARR_LEN       1024
#define NR_ITERATIONS 10000

typedef struct
{
    float lo;
    float hi;
} range0;

range0 ranges0[] = {
    {-128000.0f, -31.4f},
    {-31.4f, -6.28f},
    {-6.28f, -3.14f},
    {-3.14f, 0.0f},
    {0.0f, 3.14f},
    {3.14f, 6.28f},
    {6.28f, 31.4f},
    {31.4f, 128000.0f}
};

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range0))

static __attribute__((__aligned__(8))) float a0[ARR_LEN];
static __attribute__((__aligned__(8))) float a1[ARR_LEN];

static int32_t qhl_cot_af(float_a8_t *input, float_a8_t *output, uint32_t size)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhmath_cot_af(input, output, size);
    #endif
}

int main(void)
{
    #if (RUN_ON_HVX == 1)
        printf("Not supported for vector\n");
        return 0;
    #endif

    for (int i = 0; i < ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT0;
        float lo = ranges0[range_index].lo;
        float hi = ranges0[range_index].hi;
        a0[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }

    qhl_cot_af(a0, a1, ARR_LEN);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhl_cot_af(a0, a1, ARR_LEN);
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhl_cot_af  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
