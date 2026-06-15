#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**=============================================================================
@file
    bench_atan2_af.c

@brief
    Benchmark for measuring performance of qhmath_atan2_af function.

    Benchmark measures number of cycles needed for executing qhmath_atan2_af function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

Copyright (c) 2019 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "qhmath.h"
#include "qhl_common.h"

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

int main(void)
{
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

    qhmath_atan2_af(a0, a1, a2, ARR_LEN);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhmath_atan2_af(a0, a1, a2, ARR_LEN);
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhmath_atan2_af  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
#endif // RUN_ON_HVX == 1
