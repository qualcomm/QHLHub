/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_integrate_aw.c

@brief
    Accuracy test for qhblas_hvx_matrix_integrate_aw (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_matrix_integrate_aw(int32_t *input, int32_t *output,
                                        uint32_t m, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_integrate_aw(input, output, m, n);
#else
    return 0;
#endif
}

#define M      128
#define N      200

static int32_t input_arr[M * N];
static int32_t output[M * N];
static int32_t ref_output[M * N];

static void fill_random_input(int32_t *data, uint32_t m, uint32_t n)
{
    for (uint32_t i = 0; i < m * n; ++i) {
        int32_t sign = (rand() % 2 == 0) ? 1 : -1;
        data[i] = sign * static_cast<int32_t>(rand() >> 15);
    }
}

static void generate_ref_output(uint32_t m, uint32_t n)
{
    int32_t sum = 0;
    for (uint32_t j = 0; j < n; ++j) {
        sum += input_arr[j];
        ref_output[j] = sum;
    }
    for (uint32_t i = 1; i < m; ++i) {
        sum = 0;
        for (uint32_t j = 0; j < n; ++j) {
            sum += input_arr[i * n + j];
            ref_output[i * n + j] = (int32_t)(sum + ref_output[(i - 1) * n + j]);
        }
    }
}

TEST(MatrixIntegrateAwTest, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_integrate_aw(nullptr,   output,  M, N), -1);
    EXPECT_EQ(qhl_matrix_integrate_aw(input_arr, nullptr, M, N), -1);
    EXPECT_EQ(qhl_matrix_integrate_aw(nullptr,   nullptr, M, N), -1);
    EXPECT_EQ(qhl_matrix_integrate_aw(input_arr, output,  0, N), -1);
    EXPECT_EQ(qhl_matrix_integrate_aw(input_arr, output,  M, 0), -1);
    EXPECT_EQ(qhl_matrix_integrate_aw(input_arr, output,  0, 0), -1);
}

TEST(MatrixIntegrateAwTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr, M, N);
    generate_ref_output(M, N);

    EXPECT_EQ(qhl_matrix_integrate_aw(input_arr, output, M, N), 0);

    for (size_t i = 0; i < static_cast<size_t>(M) * N; ++i)
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_matrix_integrate_aw\n";
    return 0;
#endif
}
