/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_matrix_sym_rank_k_update_aqf32.c

@brief
    Benchmark for measuring performance of qhblas_hvx_matrix_sym_rank_k_update_aqf32 function.

    Benchmark measures number of cycles needed for executing qhblas_hvx_matrix_sym_rank_k_update_aqf32 function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and cycles per member (CPM) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls
    CPM = CPC / (height_of_output_mtx * width_of_output_mtx)

=============================================================================**/

#if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#include "qhmath.h"
#if (RUN_ON_HVX == 1)
    #include "qhblas_hvx.h"
    #include "hvx_internal.h"
#endif

//#define NR_OF_ITERATIONS 10000
#undef VEC_LEN
#undef VEC_LEN
#define VEC_LEN 10

#define N 128

//typedef struct { float lo; float hi; } range_float_t;
//typedef struct { uint32_t lo; uint32_t hi; } range_uint32_t;

static range_float_t ranges0[] = {
    {-10000.0f, -0.001f},
    {-0.001f, -0.0f},
    {0.0f, 0.001f},
    {0.001f, 10000.0f},
};

static range_uint32_t vector_ranges[] = {
    {0, 100},
    {100, 500},
    {500, 1000},
    {1000, 5000},
};

static uint32_t lengths_of_arrays[VEC_LEN];
static float *input_mtx1;
static float *input_mtx2;

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(*ranges0))
#define RANGE_VECTOR (sizeof(vector_ranges) / sizeof(*vector_ranges))

static int32_t qhl_matrix_sym_rank_k_update_aqf32(uint32_t* restrict input_matrix1, uint32_t* restrict input_matrix2, uint32_t* restrict output, uint32_t n, uint32_t m)
{
    #if (RUN_ON_HVX == 1)
        return qhblas_hvx_matrix_sym_rank_k_update_aqf32(input_matrix1, input_matrix2, output, n, m);
    #else
        return 0;
    #endif
}

#if (RUN_ON_HVX == 1)
    static qf32_t convert_float_to_qf32_helper(float sf)
    {
        qhl_hvx_vector_array temp_in;
        qhl_hvx_vector_array temp_out;
        temp_in.float32_array[0] = sf;

        temp_out.vector = Q6_Vqf32_vadd_VsfVsf(temp_in.vector, Q6_V_vzero());
        return temp_out.qf32_array[0];
    }

    void convert_to_qf32(float *in, qf32_t *out, int row, int col)
    {
        for(size_t i = 0; i < row; i++)
        {
            for(size_t j = 0; j < col; j++)
            {
                out[i*col+j] = convert_float_to_qf32_helper(in[i*col+j]);
            }
        }
    }
#endif


static void clear_cache(uint32_t length)
{
#if __hexagon__
    //hexagon_buffer_cleaninv((uint8_t *)input_mtx1, N * N * sizeof(float));
    //hexagon_buffer_cleaninv((uint8_t *)input_mtx2, N * length * sizeof(float));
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

    performance_high();
    printf("Benchmark for qhl_matrix_sym_rank_k_update_aqf32 function:\n");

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
        input_mtx1 = (float*)malloc(N*N*sizeof(float));
        input_mtx2 = (float*)malloc(N*length*sizeof(float));
        uint32_t *in_mtx1_qf32 = (uint32_t*)malloc(N*N*sizeof(uint32_t));
        uint32_t *in_mtx2_qf32 = (uint32_t*)malloc(N*length*sizeof(uint32_t));
        uint32_t *op_qf32 = (uint32_t*)malloc(N*N*sizeof(uint32_t));

        for (uint32_t k = 0; k < N * N; ++k)
        {
            uint32_t range_index = k % RANGE_CNT0;
            float lo = ranges0[range_index].lo;
            float hi = ranges0[range_index].hi;
            input_mtx1[k] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
        }
        for (uint32_t k = 0; k < N * length; ++k)
        {
            uint32_t range_index = k % RANGE_CNT0;
            float lo = ranges0[range_index].lo;
            float hi = ranges0[range_index].hi;
            input_mtx2[k] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
        }
        #if(RUN_ON_HVX == 1)
            convert_to_qf32(input_mtx1, in_mtx1_qf32, N, N);
            convert_to_qf32(input_mtx2, in_mtx2_qf32, N, length);
        #endif
        for (uint32_t j = 0; j < NR_OF_ITERATIONS; ++j)
        {
            clear_cache(length);
            measurement_start();
            qhl_matrix_sym_rank_k_update_aqf32(in_mtx1_qf32, in_mtx2_qf32, op_qf32, N, length);
            measurement_finish();
            cpc += measurement_get_cycles();
            uspc += measurement_get_us();
        }
        cpc /= (double)NR_OF_ITERATIONS;
        cpm = cpc / (double)(N * length);
        uspc /= (double)NR_OF_ITERATIONS;
        uspm = uspc / (double)(N * length);
        length_sum += N * length;
        cpc_sum += cpc;
        uspc_sum += uspc;
        printf("  %11.4f CPC %11.4f MPS |  %11.4f CPM  %11.4f MPSpm | matix1 size = %lux%lu | matix2 size = %lux%lu\n",
               cpc, 1.0 / uspc, cpm, 1.0 / uspm, (unsigned long)N, (unsigned long)N, (unsigned long)N, (unsigned long)length);
        free(input_mtx1);
        free(input_mtx2);
        free(in_mtx1_qf32);
        free(in_mtx2_qf32);
        free(op_qf32);
    }
    cpm_sum = cpc_sum / (double)length_sum;
    uspm_sum = uspc_sum / (double)length_sum;
    printf("\nSummary:\n");
    printf("  %11.4f CPC %11.4f MPS | %11.4f CPM %11.4f MPSPM\n",
           cpc_sum, 1.0 / uspc_sum, cpm_sum, 1.0 / uspm_sum);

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
