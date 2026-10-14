/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_matrix_mpy_af.c

@brief
    Accuracy test for qhblas_hvx_matrix_matrix_mpy_af (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_matrix_matrix_mpy_af(float *input_matrix1, float *input_matrix2,
                                         float *output, uint32_t m, uint32_t k, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_matrix_mpy_af(input_matrix1, input_matrix2, output, m, k, n);
#else
    return 0;
#endif
}

#define M         64
#define K         64
#define N         128
#define TOLERANCE 0.001f

static const float ranges[][2] = {
    { -1.0f,   -1.0f   },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static float input_mtx1[M * K];
static float input_mtx2[K * N];
static float output_arr[M * N];
static float ref_output[M * N];

static void fill_random_input(float *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const float lo = ranges[i % num_ranges][0];
        const float hi = ranges[i % num_ranges][1];
        arr[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }
}

static void generate_ref_output(uint32_t m, uint32_t k, uint32_t n)
{
    memset(ref_output, 0, sizeof(float) * m * n);
    for (uint32_t i = 0; i < m; ++i)
        for (uint32_t j = 0; j < n; ++j) {
            float sum = 0.0f;
            for (uint32_t p = 0; p < k; ++p)
                sum += input_mtx1[i * k + p] * input_mtx2[p * n + j];
            ref_output[i * n + j] = sum;
        }
}

TEST(MatrixMatrixMpyAfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_matrix_mpy_af(nullptr,     input_mtx2,  output_arr, M, K, N), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_af(input_mtx1,  nullptr,     output_arr, M, K, N), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_af(input_mtx1,  input_mtx2,  nullptr,    M, K, N), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_af(input_mtx1,  input_mtx2,  output_arr, 0, K, N), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_af(input_mtx1,  input_mtx2,  output_arr, M, 0, N), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_af(input_mtx1,  input_mtx2,  output_arr, M, K, 0), -1);
}

TEST(MatrixMatrixMpyAfTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_mtx1, M * K);
    fill_random_input(input_mtx2, K * N);
    generate_ref_output(M, K, N);

    EXPECT_EQ(qhl_matrix_matrix_mpy_af(input_mtx1, input_mtx2, output_arr, M, K, N), 0);

    for (uint32_t i = 0; i < M * N; ++i)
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
    std::cout << "No scalar kernel supported for qhl_matrix_matrix_mpy_af\n";
    return 0;
#endif
}
