/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#include "qhblas_test.h"

#if (RUN_ON_HVX == 1)
    #include "qhmath_hvx.h"
#endif

#define VEC_LEN          10
#define VEC_MAX_ARR_LEN  100000

static range_float_t ranges0[] =
{
    { -100.0f, -1.0f   },
    { -1.0f,   -0.0f   },
    {  0.0f,    1.0f   },
    {  1.0f,    100.0f },
    { -50.0f,  -0.0f   },
    {  0.0f,    50.0f  },
    {  0.0f,    5.0f   },
    {  5.0f,    20.0f  }
};

static range_float_t ranges1[] =
{
    { -100.0f, -1.0f   },
    { -1.0f,   -0.0f   },
    {  0.0f,    1.0f   },
    {  1.0f,    100.0f },
    {  50.0f,   0.0f   },
    { -0.0f,   -50.0f  },
    {  5.0f,    20.0f  },
    {  0.0f,    5.0f   }
};

static range_uint32_t vector_ranges[] =
{
    { 0,     10     },
    { 10,    100    },
    { 100,   1000   },
    { 1000,  10000  },
    { 10000, 100000 }
};

static int32_t qhl_div_ahf(__fp16 *input_num, __fp16 *input_den, __fp16 *output, uint32_t size)
{
    #if (RUN_ON_HVX == 1)
        return qhmath_hvx_div_ahf(input_num, input_den, output, size);
    #else
        return 0;
    #endif
}

static uint32_t lengths_of_arrays[VEC_LEN];
static __fp16 n_arr[VEC_MAX_ARR_LEN];
static __fp16 d_arr[VEC_MAX_ARR_LEN];
static __fp16 output[VEC_MAX_ARR_LEN];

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

    /* Initialize n_arr from ranges0 */
    uint32_t range_cnt0 = sizeof(ranges0)/sizeof(*ranges0);
    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t idx = i % range_cnt0;
        n_arr[i] = (__fp16)(ranges0[idx].lo + (float)((double)(ranges0[idx].hi - ranges0[idx].lo) * rand() / RAND_MAX));
    }

    /* Initialize d_arr from ranges1 */
    uint32_t range_cnt1 = sizeof(ranges1)/sizeof(*ranges1);
    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t idx = i % range_cnt1;
        d_arr[i] = (__fp16)(ranges1[idx].lo + (float)((double)(ranges1[idx].hi - ranges1[idx].lo) * rand() / RAND_MAX));
    }

    printf("Benchmark: qhl_div_ahf\n");
    double cpc_sum = 0.0, uspc_sum = 0.0;
    uint64_t length_sum = 0;
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        double cpc = 0.0, uspc = 0.0;
        uint32_t length = lengths_of_arrays[i];
        for (uint32_t j = 0; j < NR_OF_ITERATIONS; ++j)
        {
#if __hexagon__
            hexagon_buffer_cleaninv((uint8_t *)n_arr, length*sizeof(__fp16));
            hexagon_buffer_cleaninv((uint8_t *)d_arr, length*sizeof(__fp16));
#endif
            measurement_start();
            qhl_div_ahf(n_arr, d_arr, output, length);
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
