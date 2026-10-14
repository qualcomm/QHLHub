/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_matrix_integrate_ahf.c

@brief
    Benchmark for measuring performance of qhblas_hvx_matrix_integrate_ahf function.

    Benchmark measures number of cycles needed for executing qhblas_hvx_matrix_integrate_ahf function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#include "qhmath.h"
#if (RUN_ON_HVX == 1)
    #include "qhblas_hvx.h"
#endif

//#define NR_OF_ITERATIONS 10000
#undef VEC_LEN
#undef VEC_LEN
#define VEC_LEN 20
#undef VEC_MAX_ARR_LEN
#define VEC_MAX_ARR_LEN  1024

//typedef struct { float lo; float hi; } range_float16_t;
//typedef struct { uint32_t lo; uint32_t hi; } range_uint32_t;

static range_float16_t ranges0[] = {
    {  -10000.0 , -1000.0  },
    {  -1000.0  ,  1000.0  },
    {   1000.0  ,  10000.0 }
};

static range_uint32_t vector_ranges[] = {
    { 0,    128     },
    { 128,   512    },
    { 512,   1000   },
    { 1000,  2000   },
};

static uint32_t lengths_of_arrays[VEC_LEN];
static __fp16 input_arr[VEC_MAX_ARR_LEN];
static __fp16 output[VEC_MAX_ARR_LEN];

#define RANGE_CNT0   (sizeof(ranges0)/sizeof(*ranges0))
#define RANGE_VECTOR (sizeof(vector_ranges)/sizeof(*vector_ranges))

static int32_t qhl_matrix_integrate_ahf(__fp16* input, __fp16* output, uint32_t m, uint32_t n)
{
    #if (RUN_ON_HVX == 1)
        return qhblas_hvx_matrix_integrate_ahf(input, output, m, n);
    #else
        return 0;
    #endif
}

int main(void)
{
    #if(RUN_ON_HVX != 1)
        printf("Not supported for scalar\n");
        return 0;
    #endif

    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_VECTOR;
        uint32_t lo = vector_ranges[range_index].lo;
        uint32_t hi = vector_ranges[range_index].hi;
        lengths_of_arrays[i] = lo + ((uint32_t)(((float)(hi - lo)) * (ABSF((float)rand() / (float)RAND_MAX))));
    }

    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT0;
        float lo = ranges0[range_index].lo;
        float hi = ranges0[range_index].hi;
        input_arr[i] = (__fp16)(lo + (hi - lo) * ((float)rand() / (float)RAND_MAX));
    }

    performance_high();
    printf("Benchmark for qhl_matrix_integrate_ahf function:\n");

    double cpc_sum = 0.0;
    double uspc_sum = 0.0;
    uint64_t length_sum = 0;
    for (uint32_t i = 1; i < VEC_LEN; ++i)
    {
        double cpc = 0.0, uspc = 0.0;
        uint32_t length = lengths_of_arrays[i] * lengths_of_arrays[i-1];
        for (uint32_t j = 0; j < NR_OF_ITERATIONS; ++j)
        {
#if __hexagon__
            //hexagon_buffer_cleaninv((uint8_t *)input_arr, length*sizeof(__fp16));
#endif
            measurement_start();
            qhl_matrix_integrate_ahf(input_arr, output, lengths_of_arrays[i], lengths_of_arrays[i-1]);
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
        printf("  %11.4f CPC %11.4f USPC | %11.4f CPM %11.4f USPM | vector length = %u | matrix size %u x %u\n",
               cpc, uspc, cpm, uspm, length, lengths_of_arrays[i], lengths_of_arrays[i-1]);
    }
    double cpm_sum  = cpc_sum  / (double)length_sum;
    double uspm_sum = uspc_sum / (double)length_sum;
    printf("\nSummary:\n");
    printf("  %11.4f CPC %11.4f USPC | %11.4f CPM %11.4f USPM | total elements = %llu\n",
           cpc_sum, uspc_sum, cpm_sum, uspm_sum, (unsigned long long)length_sum);

    performance_normal();
    return 0;
}

#else /* __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79 */
#include <stdio.h>
int main()
{
    printf("Not supported!\n");
    return 0;
}
#endif /* __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79 */
