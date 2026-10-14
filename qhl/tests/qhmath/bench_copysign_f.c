/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_copysign_f.c

@brief
    Benchmark for measuring performance of qhmath_copysign_f function.

    Benchmark measures number of cycles needed for executing qhmath_copysign_f function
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
    float lo;
    float hi;
} range_float_t;*/

range_float_t ranges_a0[] = {
  {-10000.0f, -1.0f},
  {-1.0f, 0.0f},
  {0.0f, 1.0f},
  {1.0f, 10000.0f}
};

range_float_t ranges_a1[] = {
  {-1000.0f, -1.0f},
  {0.0f, 1.0f},
  {-1000.0f, -1.0f},
  {1.0f, 1000.0f}
};

#define RANGE_CNT (sizeof(ranges_a0) / sizeof(*ranges_a0))

static float a0[ARR_LEN];
static float a1[ARR_LEN];
static float r[ARR_LEN];

static float qhl_copysign_f(float x, float y)
{
    #if (RUN_ON_HVX == 1)
        return 0;
    #else
        return qhmath_copysign_f(x, y);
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
        float lo0 = ranges_a0[ri].lo;
        float hi0 = ranges_a0[ri].hi;
        a0[i] = lo0 + (hi0 - lo0) * ((float)rand() / (float)RAND_MAX);

        float lo1 = ranges_a1[ri].lo;
        float hi1 = ranges_a1[ri].hi;
        a1[i] = lo1 + (hi1 - lo1) * ((float)rand() / (float)RAND_MAX);
    }

    r[0] = qhl_copysign_f(a0[0], a1[0]);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        for (int j = 0; j < ARR_LEN; ++j)
        {
            r[j] = qhl_copysign_f(a0[j], a1[j]);
        }
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhl_copysign_f  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
