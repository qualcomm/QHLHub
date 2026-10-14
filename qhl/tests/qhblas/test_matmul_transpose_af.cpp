/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matmul_transpose_af.c

@brief
    Accuracy test for qhblas_hvx_matmul_transpose_af (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <iostream>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_matmul_transpose_af(float *restrict input_matrix1, float *restrict input_matrix2,
                                        float *restrict output, uint32_t m, uint32_t n, uint32_t p) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matmul_transpose_af(input_matrix1, input_matrix2, output, m, n, p);
#else
    return 0;
#endif
}

#define M         16
#define N         100
#define P         140
#define TOLERANCE 1e-4f

static float input_mtx1[M * N];
static float input_mtx2[P * N];
static float output_arr[M * P];
static float ref_output[M * P];

static void fill_random_input(float *arr, size_t len)
{
    for (size_t i = 0; i < len; ++i)
        arr[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
}

static void generate_ref_output(uint32_t m, uint32_t n, uint32_t p)
{
    for (uint32_t i = 0; i < m; ++i)
        for (uint32_t j = 0; j < p; ++j) {
            float sum = 0.0f;
            for (uint32_t k = 0; k < n; ++k)
                sum += input_mtx1[i * n + k] * input_mtx2[j * n + k];
            ref_output[i * p + j] = sum;
        }
}

TEST(MatmulTransposeAfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_matmul_transpose_af(nullptr,     input_mtx2,  output_arr, M, N, P), -1);
    EXPECT_EQ(qhl_matmul_transpose_af(input_mtx1,  nullptr,     output_arr, M, N, P), -1);
    EXPECT_EQ(qhl_matmul_transpose_af(input_mtx1,  input_mtx2,  nullptr,    M, N, P), -1);
    EXPECT_EQ(qhl_matmul_transpose_af(input_mtx1,  input_mtx2,  output_arr, 0, N, P), -1);
    EXPECT_EQ(qhl_matmul_transpose_af(input_mtx1,  input_mtx2,  output_arr, M, 0, P), -1);
    EXPECT_EQ(qhl_matmul_transpose_af(input_mtx1,  input_mtx2,  output_arr, M, N, 0), -1);
}

TEST(MatmulTransposeAfTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_mtx1, M * N);
    fill_random_input(input_mtx2, P * N);
    generate_ref_output(M, N, P);

    EXPECT_EQ(qhl_matmul_transpose_af(input_mtx1, input_mtx2, output_arr, M, N, P), 0);

    for (uint32_t i = 0; i < M * P; ++i) {
        float denom = std::fabs(ref_output[i]) > 1.0f ? std::fabs(ref_output[i]) : 1.0f;
        EXPECT_LT(std::fabs(output_arr[i] - ref_output[i]) / denom, TOLERANCE)
            << "Mismatch at index " << i;
    }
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
    std::cout << "No scalar kernel supported for qhl_matmul_transpose_af\n";
    return 0;
#endif
}
