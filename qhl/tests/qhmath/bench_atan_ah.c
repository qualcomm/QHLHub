/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "qhl_common.h"

#if RUN_ON_HVX == 1
    #include "qhmath_hvx.h"
#else
    #include "qhmath.h"
#endif

#define ARR_LEN       1024
#define NR_ITERATIONS 10000

#if RUN_ON_HVX == 1
    static range_int16_t ranges0[] =
    {
        {  INT16_MIN, -100       },
        { -100,        100       },
        {  100,        INT16_MAX }
    };
#else
    static range_int32_t ranges0[] =
    {
        {-16777216, 16777215}
    };
#endif

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(*ranges0))

#if RUN_ON_HVX == 1
    static int16_t input[ARR_LEN];
    static int16_t output[ARR_LEN];
#else
    static __attribute__((__aligned__(8))) int32_t input[ARR_LEN];
    static __attribute__((__aligned__(8))) int16_t output[ARR_LEN];
#endif

#if RUN_ON_HVX == 1
static int32_t qhl_atan_ah(int16_t *input, int16_t *output, uint32_t size)
{
    return qhmath_hvx_atan_ah(input, output, size);
}
#else
static int32_t qhl_atan_ah(int32_t *input, int16_t *output, uint32_t size)
{
    return qhmath_atan_ah(input, output, size);
}
#endif

int main(void)
{
    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        uint32_t idx = i % RANGE_CNT0;
#if RUN_ON_HVX == 1
        input[i] = ranges0[idx].lo + (int16_t)((double)(ranges0[idx].hi - ranges0[idx].lo) * rand() / RAND_MAX);
#else
        int32_t lo = ranges0[idx].lo;
        int32_t hi = ranges0[idx].hi;
        input[i] = lo + (int32_t)(rand() % ((int64_t)(hi - lo) + 1));
#endif
    }

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhl_atan_ah(input, output, ARR_LEN);
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
#if RUN_ON_HVX == 1
    printf("Benchmark: qhmath_hvx_atan_ah (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
#else
    printf("Benchmark: qhmath_atan_ah (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
#endif
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
