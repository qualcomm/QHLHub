#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**=============================================================================
@file
    bench_matrix_inverse3x3_ah.c

@brief
    Benchmark for measuring performance of matrix_inverse3x3_ah function.

    Benchmark measures number of cycles needed for executing matrix_inverse3x3_ah function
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
#include "qhblas.h"
#include "qhblas_test.h"

#define ARR_LEN         1024
#define NR_ITERATIONS   10000
#undef VEC_LEN
#undef VEC_LEN
#define VEC_LEN         10
#undef VEC_MAX_ARR_LEN
#define VEC_MAX_ARR_LEN 100000

#undef MATRIX_N
#define MATRIX_N 3

//typedef struct { int16_t lo; int16_t hi; } range_uint16_t;

range_uint16_t ranges0[] = {
    {INT16_MIN, -1000},
    {-1000, -100},
    {-100, 100},
    {100, 1000},
    {1000, INT16_MAX}
};

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range_uint16_t))

uint32_t lengths_of_arrays[VEC_LEN];
int32_t a1[MATRIX_N*MATRIX_N];
int16_t **matrix_vector;
int32_t r;

int main(int argc, char const *argv[])
{
    performance_high();

    printf("Benchmark for matrix inverse 3x3 16bit\n\n");

    // BENCH_MATRIX_INPUT_INIT_H(VEC_LEN, MATRIX_N)
    matrix_vector = malloc(VEC_LEN * sizeof(int16_t *));
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        matrix_vector[i] = malloc(MATRIX_N * MATRIX_N * sizeof(int16_t));
        lengths_of_arrays[i] = MATRIX_N * MATRIX_N;
    }

    // BENCH_AH4_INPUT_INIT_MATRIX
    {
        float lo0, hi0;
        uint32_t range_index0;
        for (uint16_t j = 0; j < VEC_LEN; j++)
        {
            for (uint32_t i = 0; i < lengths_of_arrays[j]; ++i)
            {
                range_index0 = i % RANGE_CNT0;
                lo0 = ranges0[range_index0].lo;
                hi0 = ranges0[range_index0].hi;
                matrix_vector[j][i] = (int16_t)(lo0 + (((float)(hi0 - lo0)) * (((float)rand() / (float)RAND_MAX))));
            }
        }
    }

    printf("Benchmark for __qhblas_matrix_inverse3x3_ah function:\n");

    double cpc = 0.0;
    double cpm = 0.0;
    double length_sum = 0.0;

    for (uint32_t j = 0; j < VEC_LEN; ++j)
    {
        uint64_t p_cycles_start = read_pcycles();
        for (uint32_t i = 0; i < NR_ITERATIONS; ++i)
        {
            r = __qhblas_matrix_inverse3x3_ah(matrix_vector[j], a1);
        }
        uint64_t p_cycles_end = read_pcycles();
        cpc += CYCLES_PER_CALL(NR_ITERATIONS, p_cycles_end - p_cycles_start);
        length_sum += lengths_of_arrays[j];
    }

    cpm = cpc / length_sum;
    printf("  %-8s:  %7.4f CPC | %5.2f cycles per member count\n",
           "__qhblas_matrix_inverse3x3_ah", cpc, cpm);

    // cleanup
    for (uint32_t i = 0; i < VEC_LEN; ++i)
        free(matrix_vector[i]);
    free(matrix_vector);

    performance_normal();

    return 0;
}
#endif // RUN_ON_HVX == 1
