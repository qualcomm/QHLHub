/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_matrix_sym_rank_k_update_af.c

@brief
    Accuracy test for qhblas_hvx_matrix_sym_rank_k_update_af (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_matrix_sym_rank_k_update_af(float *restrict input_matrix1,
                                                float *restrict input_matrix2,
                                                float *restrict output,
                                                uint32_t n, uint32_t m) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_sym_rank_k_update_af(input_matrix1, input_matrix2, output, n, m);
#else
    return 0;
#endif
}

#define N         32
#define M         32
#define TOLERANCE 0.001f

static const float ranges[][2] = {
    { -1.0f,   -1.0f   },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static float A[N * N];
static float B[N * M];
static float output_arr[N * N];
static float ref_output[N * N];

static void fill_random_input(float *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const float lo = ranges[i % num_ranges][0];
        const float hi = ranges[i % num_ranges][1];
        arr[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }
}

static void make_symmetric(float *mtx, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i)
        for (uint32_t j = i; j < n; ++j)
            mtx[i * n + j] = mtx[j * n + i];
}

static void generate_ref_output(uint32_t n, uint32_t m)
{
    for (uint32_t i = 0; i < n; ++i)
        for (uint32_t j = 0; j < n; ++j) {
            float sum = 0.0f;
            for (uint32_t k = 0; k < m; ++k)
                sum += B[i * m + k] * B[j * m + k];
            ref_output[i * n + j] = A[i * n + j] - sum;
        }
}

TEST(MatrixSymRankKUpdateAfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_af(nullptr, B,       output_arr, N, M), -1);
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_af(A,       nullptr, output_arr, N, M), -1);
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_af(A,       B,       nullptr,    N, M), -1);
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_af(A,       B,       output_arr, 0, M), -1);
}

TEST(MatrixSymRankKUpdateAfTest, ValidInputs)
{
    srand(12345);
    fill_random_input(A, N * N);
    fill_random_input(B, N * M);
    make_symmetric(A, N);
    generate_ref_output(N, M);

    EXPECT_EQ(qhl_matrix_sym_rank_k_update_af(A, B, output_arr, N, M), 0);

    for (uint32_t i = 0; i < N * N; ++i)
        EXPECT_LT(std::fabs(output_arr[i] - ref_output[i]), TOLERANCE)
            << "Mismatch at index " << i;
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
  #if __HEXAGON_ARCH__ >= 68
    return RUN_ALL_TESTS();
  #else
    std::cout << "HVX float not supported for this architecture\n";
    return 0;
  #endif
#else
    std::cout << "No scalar kernel supported for qhl_matrix_sym_rank_k_update_af\n";
    return 0;
#endif
}
