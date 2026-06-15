#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**=============================================================================
@file
    bench_modexp_f.c

@brief
    Benchmark for measuring performance of qhmath_modexp_f function.

    Benchmark measures number of cycles needed for executing qhmath_modexp_f function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

Copyright (c) 2019 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "qhl_common.h"
#include "qhmath.h"

#define ARR_LEN 1024
#define NR_ITERATIONS 10000

//typedef struct { float lo; float hi; } range_float_t;
//typedef struct { int32_t lo; int32_t hi; } range_int32_t;

range_float_t ranges_a0[] = {
  {-1000.0f, -1.0f},
  {-1.0f, 0.0f},
  {0.0f, 1.0f},
  {1.0f, 1000.0f}
};
range_int32_t ranges_a1[] = {
  {-127, -1},
  {-1, 0},
  {0, 1},
  {1, 127}
};

#define RANGE_CNT (sizeof(ranges_a0) / sizeof(*ranges_a0))

static float a0[ARR_LEN];
static int32_t a1[ARR_LEN];
static float r[ARR_LEN];
const int32_t new_exponent = 5;

int main(int argc, char const *argv[])
{
    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        uint32_t idx = i % RANGE_CNT;
        a0[i] = ranges_a0[idx].lo + (ranges_a0[idx].hi - ranges_a0[idx].lo) * ((float)rand() / (float)RAND_MAX);
        a1[i] = ranges_a1[idx].lo + (int32_t)((float)(ranges_a1[idx].hi - ranges_a1[idx].lo) * ((float)rand() / (float)RAND_MAX));
    }

    r[0] = qhmath_modexp_f(a0[0], new_exponent);

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        for (int j = 0; j < ARR_LEN; ++j)
        {
            r[j] = qhmath_modexp_f(a0[j], new_exponent);
        }
    }
    measurement_finish();

    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhmath_modexp_f  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
#endif // RUN_ON_HVX == 1
