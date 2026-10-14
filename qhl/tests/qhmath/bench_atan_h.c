/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_atan_h.c

@brief
    Benchmark for measuring performance of qhmath_atan_h function.

    Benchmark measures number of cycles needed for executing qhmath_atan_h function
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

#define ARR_LEN       1024
#define NR_ITERATIONS 10000

/*typedef struct
{
    int32_t lo;
    int32_t hi;
} range_int32_t;*/

range_int32_t ranges[] = {
    {-2147483648, -65535},
    {-65535, 0},
    {0, 65535},
    {65535, 2147483647}
};

#define RANGE_CNT (sizeof(ranges) / sizeof(range_int32_t))

int32_t a[ARR_LEN];
uint32_t r[ARR_LEN];

static int16_t qhl_atan_h(int32_t x)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhmath_atan_h(x);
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
        uint32_t ri = i % RANGE_CNT;
        int32_t lo = ranges[ri].lo;
        int32_t hi = ranges[ri].hi;
        a[i] = lo + (int32_t)(rand() % ((int64_t)(hi - lo) + 1));
    }

    r[0] = qhl_atan_h(a[0]);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        for (int j = 0; j < ARR_LEN; ++j)
        {
            r[j] = qhl_atan_h(a[j]);
        }
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhl_atan_h  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
