/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_aw_matrix_integrate_ah.c

@brief
    Accuracy test for qhblas_hvx_aw_matrix_integrate_ah (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_aw_matrix_integrate_ah(int16_t *input, int32_t *output,
                                           uint32_t m, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_aw_matrix_integrate_ah(input, output, m, n);
#else
    return 0;
#endif
}

#define M      128
#define N      200

static int16_t input_arr[M * N];
static int32_t output[M * N];
static int32_t ref_output[M * N];

static void fill_random_input(int16_t *data, uint32_t m, uint32_t n)
{
    for (uint32_t i = 0; i < m * n; ++i) {
        int16_t sign = (rand() % 2 == 0) ? 1 : -1;
        data[i] = static_cast<int16_t>(sign * (rand() >> 20));
    }
}

static void generate_ref_output(uint32_t m, uint32_t n)
{
    int32_t sum = 0;
    for (uint32_t j = 0; j < n; ++j) {
        sum += static_cast<int32_t>(input_arr[j]);
        ref_output[j] = sum;
    }
    for (uint32_t i = 1; i < m; ++i) {
        sum = 0;
        for (uint32_t j = 0; j < n; ++j) {
            sum += static_cast<int32_t>(input_arr[i * n + j]);
            ref_output[i * n + j] = (int32_t)(sum + ref_output[(i - 1) * n + j]);
        }
    }
}

TEST(AwMatrixIntegrateAhTest, InvalidInputs)
{
    EXPECT_EQ(qhl_aw_matrix_integrate_ah(nullptr,   output,  M, N), -1);
    EXPECT_EQ(qhl_aw_matrix_integrate_ah(input_arr, nullptr, M, N), -1);
    EXPECT_EQ(qhl_aw_matrix_integrate_ah(nullptr,   nullptr, M, N), -1);
    EXPECT_EQ(qhl_aw_matrix_integrate_ah(input_arr, output,  0, N), -1);
    EXPECT_EQ(qhl_aw_matrix_integrate_ah(input_arr, output,  M, 0), -1);
    EXPECT_EQ(qhl_aw_matrix_integrate_ah(input_arr, output,  0, 0), -1);
}

TEST(AwMatrixIntegrateAhTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr, M, N);
    generate_ref_output(M, N);

    EXPECT_EQ(qhl_aw_matrix_integrate_ah(input_arr, output, M, N), 0);

    for (size_t i = 0; i < static_cast<size_t>(M) * N; ++i)
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_aw_matrix_integrate_ah\n";
    return 0;
#endif
}
