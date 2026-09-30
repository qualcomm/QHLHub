/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#if RUN_ON_HVX == 1

/**=============================================================================
@file
    bench_clipping_ah.c

@brief
    Benchmark for measuring performance of qhmath_hvx_clipping_ah function.

    Benchmark measures number of cycles needed for executing
    qhmath_hvx_clipping_ah function certain number of times
    on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#include "qhmath_hvx.h"

//#define NR_OF_ITERATIONS 10000
#undef VEC_LEN
#define VEC_LEN          10
#undef VEC_MAX_ARR_LEN
#define VEC_MAX_ARR_LEN  100000

static range_int16_t ranges0[] =
{
    {  INT16_MIN, -100       },
    { -100,        100       },
    {  100,        INT16_MAX }
};

static range_uint32_t vector_ranges[] =
{
    { 0,     10     },
    { 10,    100    },
    { 100,   1000   },
    { 1000,  10000  },
    { 10000, 100000 }
};

static uint32_t lengths_of_arrays[VEC_LEN];
static int16_t input_arr[VEC_MAX_ARR_LEN];
static int16_t low_level = -1010;
static int16_t high_level = 1010;
static int16_t output[VEC_MAX_ARR_LEN];

int main(void)
{
    /* Initialize lengths_of_arrays from vector_ranges */
    uint32_t range_vector = sizeof(vector_ranges)/sizeof(*vector_ranges);
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        uint32_t idx = i % range_vector;
        lengths_of_arrays[i] = vector_ranges[idx].lo + (uint32_t)((double)(vector_ranges[idx].hi - vector_ranges[idx].lo) * rand() / RAND_MAX);
    }

    /* Initialize input_arr from ranges0 */
    uint32_t range_cnt0 = sizeof(ranges0)/sizeof(*ranges0);
    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t idx = i % range_cnt0;
        input_arr[i] = ranges0[idx].lo + (int16_t)((double)(ranges0[idx].hi - ranges0[idx].lo) * rand() / RAND_MAX);
    }

    printf("Benchmark: qhmath_hvx_clipping_ah\n");
    double cpc_sum = 0.0, uspc_sum = 0.0;
    uint64_t length_sum = 0;
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        double cpc = 0.0, uspc = 0.0;
        uint32_t length = lengths_of_arrays[i];
        for (uint32_t j = 0; j < NR_OF_ITERATIONS; ++j)
        {
#if __hexagon__
            //hexagon_buffer_cleaninv((uint8_t *)input_arr, length*sizeof(int16_t));
#endif
            measurement_start();
            qhmath_hvx_clipping_ah(input_arr, output, low_level, high_level, length);
            measurement_finish();
            cpc  += measurement_get_cycles();
            uspc += measurement_get_us();
        }
        cpc  /= (double)NR_OF_ITERATIONS;
        uspc /= (double)NR_OF_ITERATIONS;
        double cpm  = cpc  / (double)length;
        double uspm = uspc / (double)length;
        length_sum += length;
        cpc_sum    += cpc;
        uspc_sum   += uspc;
        printf("  %11.4f CPC %11.4f USPC | %11.4f CPM %11.4f USPM | vector length = %u\n",
               cpc, uspc, cpm, uspm, length);
    }
    double cpm_sum  = cpc_sum  / (double)length_sum;
    double uspm_sum = uspc_sum / (double)length_sum;
    printf("\nSummary:\n");
    printf("  %11.4f CPC %11.4f USPC | %11.4f CPM %11.4f USPM | total elements = %llu\n",
           cpc_sum, uspc_sum, cpm_sum, uspm_sum, (unsigned long long)length_sum);

    return 0;
}

#else

/**=============================================================================
@file
    bench_clipping_ah.c

@brief
    Benchmark qhmath_clipping_ah function.

    Benchmark measures number of cycles needed for executing qhmath_clipping_ah function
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
    int16_t lowest_value;
    int16_t highest_value;
    int16_t lowest_clip_value;
    int16_t highest_clip_value;

} test_t;

test_t ranges[] = {
    { 0, 4096, 500, 3000 },
    { -25000, 25000, -4096, 4096},
};

#define RANGE_CNT (sizeof(ranges) / sizeof(*ranges))

static __attribute__((__aligned__(8))) int16_t a[ARR_LEN];
static __attribute__((__aligned__(8))) int16_t b[ARR_LEN];

int main(void)
{
    uint64_t total_cycles_acc = 0;
    double   total_us_acc     = 0.0;

    for (int range_idx = 0; range_idx < RANGE_CNT; range_idx++)
    {
        int16_t lo = ranges[range_idx].lowest_value;
        int16_t hi = ranges[range_idx].highest_value;

        for (int i = 0; i < ARR_LEN; ++i)
        {
            a[i] = lo + (rand()) / (RAND_MAX / (hi - lo));
        }

        qhmath_clipping_ah(a, b, ARR_LEN, ranges[range_idx].lowest_clip_value, ranges[range_idx].highest_clip_value);

        measurement_start();
        for (int i = 0; i < NR_ITERATIONS; ++i)
        {
            qhmath_clipping_ah(a, b, ARR_LEN, ranges[range_idx].lowest_clip_value, ranges[range_idx].highest_clip_value);
        }
        measurement_finish();

        total_cycles_acc += measurement_get_cycles();
        total_us_acc     += measurement_get_us();
    }

    double cpc  = (double)total_cycles_acc / ((double)NR_ITERATIONS * (double)RANGE_CNT);
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us_acc             / ((double)NR_ITERATIONS * (double)RANGE_CNT);
    double uspm = uspc / (double)ARR_LEN;
    printf("Benchmark: qhmath_clipping_ah  (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}

#endif // RUN_ON_HVX == 1
