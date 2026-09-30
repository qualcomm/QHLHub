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

typedef struct
{
    float lo;
    float hi;
} range1;

range0 ranges0[] = {
    {-10000.0f, 0.0f},
    {-1.0f, 1.0f},
    {0.0f, 10000.0f}
};
range1 ranges1[] = {
    {1.71f, 3.14f},
    {-1.71f, 1.71f},
    {-1.71f, -3.14f}
};

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range0))
#define RANGE_CNT1 (sizeof(ranges1) / sizeof(range1))

static __attribute__((__aligned__(8))) float a0[ARR_LEN];
static __attribute__((__aligned__(8))) float a1[ARR_LEN];
static __attribute__((__aligned__(8))) float a2[ARR_LEN];

static int32_t qhl_atan2_af(float_a8_t *input_x, float_a8_t *input_y, float_a8_t *output, uint32_t size)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhmath_atan2_af(input_x, input_y, output, size);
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
        uint32_t ri0 = i % RANGE_CNT0;
        float lo0 = ranges0[ri0].lo;
        float hi0 = ranges0[ri0].hi;
        a0[i] = lo0 + (hi0 - lo0) * ((float)rand() / (float)RAND_MAX);

        uint32_t ri1 = i % RANGE_CNT1;
        float lo1 = ranges1[ri1].lo;
        float hi1 = ranges1[ri1].hi;
        a1[i] = lo1 + (hi1 - lo1) * ((float)rand() / (float)RAND_MAX);
    }

    qhl_atan2_af(a0, a1, a2, ARR_LEN);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhl_atan2_af(a0, a1, a2, ARR_LEN);
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhl_atan2_af  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
