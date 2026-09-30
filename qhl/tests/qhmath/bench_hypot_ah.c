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

#define VEC_LEN           10
#define VEC_MAX_ARR_LEN   100000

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

static int32_t qhl_hypot_ah(int16_t *input_1, int16_t *input_2, int16_t *output, uint32_t size)
{
    #if (RUN_ON_HVX == 1)
        return qhmath_hvx_hypot_ah(input_1, input_2, output, size);
    #else
        return 0;
    #endif
}

static uint32_t lengths_of_arrays[VEC_LEN];
static int16_t input_arr[VEC_MAX_ARR_LEN];
static int16_t input_arr_1[VEC_MAX_ARR_LEN];
static int16_t output[VEC_MAX_ARR_LEN];

int main(void)
{
    #if(RUN_ON_HVX != 1)
        printf("Not supported for scalar\n");
        return 0;
    #endif

    uint32_t RANGE_CNT0   = sizeof(ranges0) / sizeof(*ranges0);
    uint32_t RANGE_VECTOR = sizeof(vector_ranges) / sizeof(*vector_ranges);

    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_VECTOR;
        lengths_of_arrays[i] = vector_ranges[range_index].lo
            + (uint32_t)(((float)(vector_ranges[range_index].hi - vector_ranges[range_index].lo))
                         * ((float)rand() / (float)RAND_MAX));
    }

    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT0;
        input_arr[i] = (int16_t)(ranges0[range_index].lo
            + (int16_t)(((float)(ranges0[range_index].hi - ranges0[range_index].lo))
                        * ((float)rand() / (float)RAND_MAX)));
    }

    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT0;
        input_arr_1[i] = (int16_t)(ranges0[range_index].lo
            + (int16_t)(((float)(ranges0[range_index].hi - ranges0[range_index].lo))
                        * ((float)rand() / (float)RAND_MAX)));
    }

    printf("Benchmark: qhl_hypot_ah\n");
    double cpc_sum = 0.0, uspc_sum = 0.0;
    uint64_t length_sum = 0;
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        double cpc = 0.0, uspc = 0.0;
        uint32_t length = lengths_of_arrays[i];
        for (uint32_t j = 0; j < NR_OF_ITERATIONS; ++j)
        {
#if __hexagon__
            hexagon_buffer_cleaninv((uint8_t *)input_arr, length*sizeof(int16_t));
            hexagon_buffer_cleaninv((uint8_t *)input_arr_1, length*sizeof(int16_t));
#endif
            measurement_start();
            qhl_hypot_ah(input_arr, input_arr_1, output, length);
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
