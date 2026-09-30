/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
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
    int16_t lo;
    int16_t hi;
} range_int16_t;*/

range_int16_t ranges[] =
{
    {-32768, 32767}
};

#define RANGE_CNT (sizeof(ranges) / sizeof(*ranges))

static __attribute__((__aligned__(8))) int16_t input_x[ARR_LEN];
static __attribute__((__aligned__(8))) int16_t input_y[ARR_LEN];
static __attribute__((__aligned__(8))) int16_t output[ARR_LEN];

static int32_t qhl_atan2_ah(int16_t *input_x, int16_t *input_y, int16_t *output, uint32_t size)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhmath_atan2_ah(input_x, input_y, output, size);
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
        int16_t lo = ranges[ri].lo;
        int16_t hi = ranges[ri].hi;
        input_x[i] = lo + (int16_t)((rand() % (hi - lo + 1)));
        input_y[i] = lo + (int16_t)((rand() % (hi - lo + 1)));
    }

    qhl_atan2_ah(input_x, input_y, output, ARR_LEN);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhl_atan2_ah(input_x, input_y, output, ARR_LEN);
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhl_atan2_ah  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
