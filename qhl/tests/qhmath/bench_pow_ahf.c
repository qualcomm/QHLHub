#if RUN_ON_HVX == 1

/**=============================================================================
@file
    bench_pow_ahf.c

@brief
    Benchmark for measuring performance of qhmath_hvx_pow_ahf function.

    Benchmark measures number of cycles needed for executing
    qhmath_hvx_pow_ahf function certain number of times
    on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#if __HEXAGON_ARCH__ >= 68

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#include "qhmath_hvx.h"

//#define NR_OF_ITERATIONS  10000
#undef VEC_LEN
#define VEC_LEN           10
#undef VEC_MAX_ARR_LEN
#define VEC_MAX_ARR_LEN   100000

static range_float_t ranges0[] =
{
    { -5.0f, -1.0f },
    {  0.0f,  1.0f },
    {  1.0f,  5.0f },
    {  0.0f,  5.0f },
    {  0.0f,  2.0f },
    {  2.0f,  5.0f }
};

static range_float_t ranges1[] =
{
    {  3.0f,  3.0f },
    {  0.0f,  1.0f },
    {  1.0f,  5.0f },
    { -5.0f, -0.0f },
    {  2.0f,  5.0f },
    {  0.0f,  2.0f }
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
static __fp16 x_arr[VEC_MAX_ARR_LEN];
static __fp16 y_arr[VEC_MAX_ARR_LEN];
static __fp16 output[VEC_MAX_ARR_LEN];

int main(void)
{
    uint32_t RANGE_CNT0   = sizeof(ranges0) / sizeof(*ranges0);
    uint32_t RANGE_CNT1   = sizeof(ranges1) / sizeof(*ranges1);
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
        x_arr[i] = (__fp16)(ranges0[range_index].lo
            + (float)(ranges0[range_index].hi - ranges0[range_index].lo)
              * ((float)rand() / (float)RAND_MAX));
    }

    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT1;
        y_arr[i] = (__fp16)(ranges1[range_index].lo
            + (float)(ranges1[range_index].hi - ranges1[range_index].lo)
              * ((float)rand() / (float)RAND_MAX));
    }

    printf("Benchmark: qhmath_hvx_pow_ahf\n");
    double cpc_sum = 0.0, uspc_sum = 0.0;
    uint64_t length_sum = 0;
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        double cpc = 0.0, uspc = 0.0;
        uint32_t length = lengths_of_arrays[i];
        for (uint32_t j = 0; j < NR_OF_ITERATIONS; ++j)
        {
#if __hexagon__
            //hexagon_buffer_cleaninv((uint8_t *)x_arr, length*sizeof(__fp16));
            //hexagon_buffer_cleaninv((uint8_t *)y_arr, length*sizeof(__fp16));
#endif
            measurement_start();
            qhmath_hvx_pow_ahf(x_arr, y_arr, output, length);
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

#else /* __HEXAGON_ARCH__ >= 68 */
#include <stdio.h>
int main()
{
    printf("Not supported!\n");
    return 0;
}
#endif /* __HEXAGON_ARCH__ >= 68 */

#else

int main() { return 0; }

#endif // RUN_ON_HVX == 1
