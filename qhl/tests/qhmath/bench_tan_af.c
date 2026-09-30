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
    static range_float_t ranges0[] =
    {
        { -6.3f,     -1.0f },
        { -1.0f,      1.0f },
        {  1.0f,      6.3f }

    };
#else
    static range_float_t ranges0[] = {
        { -128000.0f,  -31.4f  },
        {    -31.4f,   -6.28f  },
        {     -6.28f,  -3.14f  },
        {     -3.14f,   0.0f   },
        {      0.0f,    3.14f  },
        {      3.14f,   6.28f  },
        {      6.28f,  31.4f   },
        {     31.4f, 128000.0f }
    };
#endif

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range_float_t))

#if RUN_ON_HVX == 1
    #define float_a8_t __attribute__ ((__aligned__(8))) float      /**< 8-byte aligned float */
    static float input[ARR_LEN];
    static float output[ARR_LEN];
#else
    static __attribute__((__aligned__(8))) float input[ARR_LEN];
    static __attribute__((__aligned__(8))) float output[ARR_LEN];
#endif

static int32_t qhl_tan_af(float_a8_t *input, float_a8_t *output, uint32_t size)
{
#if RUN_ON_HVX == 1
    return qhmath_hvx_tan_af((float *)input, (float *)output, size);
#else
    return qhmath_tan_af(input, output, size);
#endif
}

int main(void)
{
    /* Initialize input from ranges0 */
    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        uint32_t idx0 = i % RANGE_CNT0;
        input[i] = ranges0[idx0].lo + (ranges0[idx0].hi - ranges0[idx0].lo) * ((float)rand() / (float)RAND_MAX);
    }

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhl_tan_af(input, output, ARR_LEN);
    }
    measurement_finish();
    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
#if RUN_ON_HVX == 1
    printf("Benchmark: qhmath_hvx_tan_af (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
#else
    printf("Benchmark: qhmath_tan_af (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
#endif
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
