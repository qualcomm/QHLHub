#if RUN_ON_HVX == 1
int main() { return 0; }
#else
 /**=============================================================================
@file
   bench_abs_h.c

@brief   Benchmark for measuring performance of qhmath_abs_h function.

        Benchmark measures number of cycles needed for executing qhmath_abs_h function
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
    int16_t lo;
    int16_t hi;
} range;

range ranges[] = {
    {-10000, -1000},
    {-1000, -500},
    {-500, -100},
    {-100, -50},
    {-50, -10},
    {-10, -1},
    {-1, 0},
    {0, 1},
    {1, 10},
    {10, 50},
    {50, 100},
    {100, 500},
    {500, 1000},
    {1000, 10000}
};

#define RANGE_CNT (sizeof(ranges) / sizeof(*ranges))

static int16_t a[ARR_LEN];
static uint16_t r[ARR_LEN];

int main(void)
{
    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT;
        int16_t lo = ranges[range_index].lo;
        int16_t hi = ranges[range_index].hi;
        a[i] = (int16_t)(lo + (rand() % (hi - lo + 1)));
    }

    r[0] = qhmath_abs_h(a[0]);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        for (int j = 0; j < ARR_LEN; ++j)
        {
            r[j] = qhmath_abs_h(a[j]);
        }
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhmath_abs_h  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
#endif // RUN_ON_HVX == 1
