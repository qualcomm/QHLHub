/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_back_substitution_af.c

@brief
    Benchmark for measuring performance of qhblas_hvx_back_substitution_af function.

    Benchmark measures number of cycles needed for executing qhblas_hvx_back_substitution_af function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and cycles per member (CPM) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls
    CPM = CPC / (height_of_output_mtx * width_of_output_mtx)

=============================================================================**/

#if __HEXAGON_ARCH__ >= 68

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
#define VEC_LEN 10

#define M 3000

//typedef struct { float lo; float hi; } range_float_t;
//typedef struct { uint32_t lo; uint32_t hi; } range_uint32_t;

static range_float_t ranges0[] = {
    {0.0f, 10.0f},
    {10.0f, 100.0f},
    {100.0f, 1000.0f},
};

static range_uint32_t vector_ranges[] = {
    {0, 10},
    {10, 500},
    {500, 3000},
};

static uint32_t lengths_of_arrays[VEC_LEN];
static float input_arr1[M * M];
static float input_arr2[M];
static float output[M];

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(*ranges0))
#define RANGE_VECTOR (sizeof(vector_ranges) / sizeof(*vector_ranges))

static int32_t qhl_back_substitution_af(float* restrict input_matrix1, float* restrict input_matrix2, float* restrict output, uint32_t m)
{
    #if (RUN_ON_HVX == 1)
        return qhblas_hvx_back_substitution_af(input_matrix1, input_matrix2, output, m);
    #else
        return 0;
    #endif
}

static void clear_cache(uint32_t length)
{
#if __hexagon__
    //hexagon_buffer_cleaninv((uint8_t *)input_arr1, length * length * sizeof(float));
    //hexagon_buffer_cleaninv((uint8_t *)input_arr2, length * sizeof(float));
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

    for (uint32_t i = 0; i < M * M; ++i)
    {
        uint32_t range_index = i % RANGE_CNT0;
        float lo = ranges0[range_index].lo;
        float hi = ranges0[range_index].hi;
        input_arr1[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }

    for (uint32_t i = 0; i < M; ++i)
    {
        uint32_t range_index = i % RANGE_CNT0;
        float lo = ranges0[range_index].lo;
        float hi = ranges0[range_index].hi;
        input_arr2[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }

    performance_high();
    printf("Benchmark for qhl_back_substitution_af function:\n");

    double cpc_sum = 0.0;
    double cpm_sum = 0.0;
    double uspc_sum = 0.0;
    double uspm_sum = 0.0;
    uint64_t length_sum = 0;
    for (uint32_t i = 0; i < RANGE_VECTOR; ++i)
    {
        double cpc = 0.0;
        double cpm = 0.0;
        double uspc = 0.0;
        double uspm = 0.0;
        uint32_t length = lengths_of_arrays[i];
        for (uint32_t j = 0; j < NR_OF_ITERATIONS; ++j)
        {
            clear_cache(length);
            measurement_start();
            qhl_back_substitution_af(input_arr1, input_arr2, output, length);
            measurement_finish();
            cpc += measurement_get_cycles();
            uspc += measurement_get_us();
        }
        cpc /= (double)NR_OF_ITERATIONS;
        cpm = cpc / (double)(length * length);
        uspc /= (double)NR_OF_ITERATIONS;
        uspm = uspc / (double)(length * length);
        length_sum += length * length;
        cpc_sum += cpc;
        uspc_sum += uspc;
        printf("  %11.4f CPC %11.4f MPS |  %11.4f CPM  %11.4f MPSpm | matix size = %lux%lu\n",
               cpc, 1.0 / uspc, cpm, 1.0 / uspm, (unsigned long)length, (unsigned long)length);
    }
    cpm_sum = cpc_sum / (double)length_sum;
    uspm_sum = uspc_sum / (double)length_sum;
    printf("\nSummary:\n");
    printf("  %11.4f CPC %11.4f MPS | %11.4f CPM %11.4f MPSPM\n",
           cpc_sum, 1.0 / uspc_sum, cpm_sum, 1.0 / uspm_sum);

    performance_normal();
    return 0;
}

#else /* __HEXAGON_ARCH__ >= 68 */
#include <stdio.h>
int main()
{
    printf("HVX float is not supported for this architecture.\n");
    return 0;
}
#endif /* __HEXAGON_ARCH__ >= 68 */
