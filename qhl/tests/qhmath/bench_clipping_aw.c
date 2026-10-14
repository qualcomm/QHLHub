/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_clipping_aw.c

@brief
    Benchmark for measuring performance of qhmath_hvx_clipping_aw function.

    Benchmark measures number of cycles needed for executing
    qhmath_hvx_clipping_aw function certain number of times
    on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#include "qhblas_test.h"

#if (RUN_ON_HVX == 1)
    #include "qhmath_hvx.h"
#endif

#define VEC_LEN          10
#define VEC_MAX_ARR_LEN  1024

static range_int32_t ranges0[] =
{
    { -200000, -10000  },
    { -10000,  -1000   },
    { -1000,    1000   },
    {  1000,    10000  },
    {  10000,   200000 }
};

static range_uint32_t vector_ranges[] =
{
    { 0,     10     },
    { 10,    100    },
    { 100,   1000   },
    { 1000,  10000  },
    { 10000, 100000 }
};

static int32_t qhl_clipping_aw(int32_t *input, int32_t *output, uint32_t size, int32_t low_level, int32_t high_level)
{
    #if (RUN_ON_HVX == 1)
        return qhmath_hvx_clipping_aw(input, output, size, low_level, high_level);
    #else
        return 0;
    #endif
}

static uint32_t lengths_of_arrays[VEC_LEN];
static int32_t input_arr[VEC_MAX_ARR_LEN];
static int32_t low_level = -1010;
static int32_t high_level = 1010;
static int32_t output[VEC_MAX_ARR_LEN];

int main(void)
{
    #if(RUN_ON_HVX != 1)
        printf("Not supported for scalar\n");
        return 0;
    #endif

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
        input_arr[i] = ranges0[idx].lo + (int32_t)((double)(ranges0[idx].hi - ranges0[idx].lo) * rand() / RAND_MAX);
    }

    printf("Benchmark: qhl_clipping_aw\n");
    double cpc_sum = 0.0, uspc_sum = 0.0;
    uint64_t length_sum = 0;
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        double cpc = 0.0, uspc = 0.0;
        uint32_t length = lengths_of_arrays[i];
        for (uint32_t j = 0; j < NR_OF_ITERATIONS; ++j)
        {
#if __hexagon__
            hexagon_buffer_cleaninv((uint8_t *)input_arr, length*sizeof(int32_t));
#endif
            measurement_start();
            qhl_clipping_aw(input_arr, output, length, low_level, high_level);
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
