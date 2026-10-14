/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_matrix_inverse_af.c

@brief
    Benchmark for measuring performance of matrix_inverse_af function.

    Benchmark measures number of cycles needed for executing matrix_inverse_af function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#if (RUN_ON_HVX != 1)
	#include "qhblas.h"
#endif

#if (RUN_ON_HVX == 1)
	#define float_a8_t __attribute__ ((__aligned__(8))) float
#endif

#define ARR_LEN         1024
#define NR_ITERATIONS   10000
#undef VEC_LEN
#define VEC_LEN         10

#undef MATRIX_N
#define MATRIX_N 2

//typedef struct { float lo; float hi; } range_float_t;

range_float_t ranges0[] = {
    {-1000.0, -100.0},
    {-100.0, -1.0},
    {-1.0, 1.0},
    {1.0, 100.0},
    {100, 1000.0}
};

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range_float_t))

uint32_t lengths_of_arrays[VEC_LEN];
__attribute__((__aligned__(8))) float **matrix_input_vector;
__attribute__((__aligned__(8))) float **matrix_output_vector;
int32_t r;

static int32_t qhl_matrix_inverse_af(float_a8_t *input_matrix, float_a8_t *output_matrix, uint32_t dimension)
{
	#if (RUN_ON_HVX == 1)
		return 0;
	#else
		return qhblas_matrix_inverse_af(input_matrix, output_matrix, dimension);
	#endif
}

int main(int argc, char const *argv[])
{
	#if (RUN_ON_HVX == 1)
		printf("Not supported for vector\n");
		return 0;
	#endif

    performance_high();

    printf("Benchmark for matrix inverse float\n\n");

    // BENCH_MATRIX_4x4_INPUT_INIT(VEC_LEN)
    matrix_input_vector = malloc(VEC_LEN * sizeof(float *));
    matrix_output_vector = malloc(VEC_LEN * sizeof(float *));
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        int32_t h = 2 + (i % 3);
        matrix_input_vector[i] = malloc(((h+2)*(h+2)) * sizeof(float));
        matrix_output_vector[i] = malloc(((h+2)*(h+2)) * sizeof(float));
        lengths_of_arrays[i] = ((h+2)*(h+2));
    }

    // BENCH_AF4_INPUT_INIT_MATRIX_NxN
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
                matrix_input_vector[j][i] = lo0 + (((float)(hi0 - lo0)) * (((float)rand() / (float)RAND_MAX)));
            }
        }
    }

    printf("Benchmark for qhl_matrix_inverse_af function:\n");

    double cpc = 0.0;
    double cpm = 0.0;
    double length_sum = 0.0;

    for (uint32_t j = 0; j < VEC_LEN; ++j)
    {
        uint64_t p_cycles_start = read_pcycles();
        for (uint32_t i = 0; i < NR_ITERATIONS; ++i)
        {
            r = qhl_matrix_inverse_af(matrix_input_vector[j], matrix_output_vector[j], lengths_of_arrays[j]);
        }
        uint64_t p_cycles_end = read_pcycles();
        cpc += CYCLES_PER_CALL(NR_ITERATIONS, p_cycles_end - p_cycles_start);
        length_sum += lengths_of_arrays[j];
    }

    cpm = cpc / length_sum;
    printf("  %-8s:  %7.4f CPC | %5.2f cycles per matrix count | %5.2f cycles per member count\n",
           "qhl_matrix_inverse_af", cpc, cpm*MATRIX_N*MATRIX_N, cpm);

    // cleanup
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        free(matrix_input_vector[i]);
        free(matrix_output_vector[i]);
    }
    free(matrix_input_vector);
    free(matrix_output_vector);

    performance_normal();

    return 0;
}
