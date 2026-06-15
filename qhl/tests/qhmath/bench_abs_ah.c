#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**=============================================================================
@file
   bench_abs_ah.c

@brief
   Benchmark for qhmath_abs_ah: absolute value on int16 array.

   Reports per-call and per-element metrics:
     CPC  - cycles per call
     CPM  - cycles per element  (CPC / ARR_LEN)
     USPC - microseconds per call
     USPM - microseconds per element  (USPC / ARR_LEN)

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

/* 8-byte-aligned int16 buffers */
static __attribute__((__aligned__(8))) int16_t input[ARR_LEN];
static __attribute__((__aligned__(8))) int16_t output[ARR_LEN];

int main(void)
{
    /* Input initialisation: uniform random values in [-32768, 32767] */
    for (int i = 0; i < ARR_LEN; ++i)
    {
        int16_t lo = -32768;
        int16_t hi =  32767;
        input[i] = lo + (int16_t)(((float)(hi - lo)) * ((float)rand() / (float)RAND_MAX));
    }

    /* Warm-up call (not measured) */
    qhmath_abs_ah(input, output, ARR_LEN);

    /* Measurement */
    measurement_start();
    for (uint32_t i = 0; i < NR_ITERATIONS; ++i)
    {
        qhmath_abs_ah(input, output, ARR_LEN);
    }
    measurement_finish();

    /* Derive metrics */
    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();

    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;

    printf("Benchmark: qhmath_abs_ah  (arr_len=%d, iterations=%d)\n",
           ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
#endif // RUN_ON_HVX == 1
