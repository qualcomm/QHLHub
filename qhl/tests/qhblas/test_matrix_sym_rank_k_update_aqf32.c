#if RUN_ON_HVX == 1
/**=============================================================================
@file
    qhblas_hvx_matrix_sym_rank_k_update_af.c.c

@brief
    Accuracy test for qhblas_hvx_matrix_sym_rank_k_update_af function

Copyright (c) 2022 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79

#include <stdio.h>
#include <stdlib.h>

#include "qhmath.h"
#include "qhblas_hvx.h"
#include "qhblas_test.h"
#include "hvx_internal.h"

#include <hexagon_sim_timer.h>

#define TOLERANCE 0.001f

static range_float_t ranges0[] = {
        {-1.0f, -1.0f},
        {-0.001f, -0.0f},
        {0.0f, 0.001f},
        {0.001f, 1.0f}
};

static range_uint32_t vector_ranges[] = {
    {1,   100},
    {200, 400}
};

static float *input_mtx1;
static float *input_mtx2;
static float *output;
static float *ref_output;

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(*ranges0))
#define RANGE_VECTOR (sizeof(vector_ranges) / sizeof(*vector_ranges))

inline static void matmul(int n, int m) {
    for(size_t i = 0; i < n; i++)
    {
        for(size_t j = 0; j < n; j++)
        {
            ref_output[i * n + j] = 0.0;
            for(int k = 0; k < m; k++)
            {
                ref_output[i * n + j] += input_mtx2[i * m + k] * input_mtx2[j * m + k];
            }
        }
    }
}

inline static void generate_ref_output(uint32_t n, uint32_t m)
{
    matmul(n, m);
    for (size_t i = 0; i < n; i++)
    {
        for (size_t j = 0; j < n; j++)
        {
            ref_output[i * n + j] = input_mtx1[i * n + j] - ref_output[i * n + j];
        }
    }
}

static float convert_qf32_to_float_helper(qf32_t qf)
{
    qhl_hvx_vector_array temp_in;
    qhl_hvx_vector_array temp_out;
    temp_in.qf32_array[0] = qf;

    temp_out.vector = Q6_Vsf_equals_Vqf32(temp_in.vector);
    return temp_out.float32_array[0];
}

static qf32_t convert_float_to_qf32_helper(float sf)
{
    qhl_hvx_vector_array temp_in;
    qhl_hvx_vector_array temp_out;
    temp_in.float32_array[0] = sf;

    temp_out.vector = Q6_Vqf32_vadd_VsfVsf(temp_in.vector, Q6_V_vzero());
    return temp_out.qf32_array[0];
}


void convert_to_float(qf32_t *in, float *out, int row, int col)
{
    for(size_t i = 0; i < row; i++)
    {
        for(size_t j = 0; j < col; j++)
        {
            out[i*col+j] = convert_qf32_to_float_helper(in[i*col+j]);
        }
    }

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

int main(void)
{
    float error;
    uint32_t pass = 0;
    uint32_t fail = 0;
    uint32_t arrN[RANGE_VECTOR], arrM[RANGE_VECTOR];
    uint32_t N, M;

    INIT_INPUT_INT32(arrN, RANGE_VECTOR, vector_ranges, RANGE_VECTOR, RAND_MAX);
    INIT_INPUT_INT32(arrM, RANGE_VECTOR, vector_ranges, RANGE_VECTOR, RAND_MAX);

    printf("Test for qhblas_hvx_matrix_sym_rank_k_update_af function:\n");

    for (uint32_t i = 0; i < RANGE_VECTOR; i++)
    {
        N = arrN[i];
        for(uint32_t j = 0; j < RANGE_VECTOR; j++)
        {
            M = arrM[j];

            input_mtx1 = (float*)malloc(N*N*sizeof(float));
            input_mtx2 = (float*)malloc(N*M*sizeof(float));
            output     = (float*)malloc(N*N*sizeof(float));
            ref_output = (float*)malloc(N*N*sizeof(float));

            uint32_t *in_mtx1_qf32 = (uint32_t*)malloc(N*N*sizeof(uint32_t));
            uint32_t *in_mtx2_qf32 = (uint32_t*)malloc(N*M*sizeof(uint32_t));
            uint32_t *op_qf32 = (uint32_t*)malloc(N*N*sizeof(uint32_t));

            INIT_INPUT_FLOAT(input_mtx1, N * N, ranges0, RANGE_CNT0, RAND_MAX);
            INIT_INPUT_FLOAT(input_mtx2, N * M, ranges0, RANGE_CNT0, RAND_MAX);

            // Make input matrix 1 symmetric
            for(int i = 0; i < N; i++) {
                for(int j = i; j < N; j++) {
                    input_mtx1[i*N+j]= input_mtx1[j*N+i];
                }
            }

            convert_to_qf32(input_mtx1, in_mtx1_qf32, N, N);
            convert_to_qf32(input_mtx2, in_mtx2_qf32, N, M);
            printf("Running accuracy tests for input matrices %dx%d and %dx%lu...\n", N, N, N, M);
            generate_ref_output(N, M);

            qhblas_hvx_matrix_sym_rank_k_update_aqf32(in_mtx1_qf32, in_mtx2_qf32, op_qf32, N, M);

            convert_to_float((uint32_t*)op_qf32, (float*)output, N, N);

            for (uint32_t j = 0; j < N*N; ++j)
            {
                error = ref_output[j] - output[j];
                if (error < 0)
                    error = -error;
                if (error > TOLERANCE)
                {
                    printf("Error: qhblas_hvx_matrix_sym_rank_k_update_af(x) = %.7f | OK = %.7f "
                            "| matrix 1 size = %u x %u | matrix 2 size = %u x %lu | j = %lu\n",
                            output[j], ref_output[j], N, N, N, M, j);
                    ++fail;
                }
                else
                {
                    ++pass;
                }
            }
            free(input_mtx1);
            free(input_mtx2);
            free(output);
            free(ref_output);
            free(in_mtx1_qf32);
            free(in_mtx2_qf32);
            free(op_qf32);
        }
    }

    printf("%s ", (fail == 0) ? "PASSED" : "FAILED");
    printf("(%lu tests passed, %lu failed)\n", pass, fail);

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
#else
int main() { return 0; }
#endif
