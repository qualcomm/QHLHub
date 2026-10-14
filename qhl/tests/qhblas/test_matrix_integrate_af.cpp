/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_integrate_af.c

@brief
    Accuracy test for qhblas_hvx_matrix_integrate_af (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_matrix_integrate_af(float *input, float *output,
                                        uint32_t m, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_integrate_af(input, output, m, n);
#else
    return 0;
#endif
}

#define M         128
#define N         200
#define TOLERANCE 5000.0f

static float input_arr[M * N];
static float output_arr[M * N];
static float ref_output[M * N];

static void fill_random_input(uint32_t m, uint32_t n)
{
    for (uint32_t i = 0; i < m * n; ++i) {
        float sign = (rand() % 2 == 0) ? 1.0f : -1.0f;
        input_arr[i] = sign * (float)(rand() % 128);
    }
}

static void generate_ref_output(uint32_t m, uint32_t n)
{
    float sum = 0.0f;
    for (uint32_t j = 0; j < n; ++j) {
        sum += input_arr[j];
        ref_output[j] = sum;
    }
    for (uint32_t i = 1; i < m; ++i) {
        sum = 0.0f;
        for (uint32_t j = 0; j < n; ++j) {
            sum += input_arr[i * n + j];
            ref_output[i * n + j] = sum + ref_output[(i - 1) * n + j];
        }
    }
}

TEST(MatrixIntegrateAfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_integrate_af(nullptr,   output_arr, M, N), -1);
    EXPECT_EQ(qhl_matrix_integrate_af(input_arr, nullptr,    M, N), -1);
    EXPECT_EQ(qhl_matrix_integrate_af(input_arr, output_arr, 0, N), -1);
    EXPECT_EQ(qhl_matrix_integrate_af(input_arr, output_arr, M, 0), -1);
}

TEST(MatrixIntegrateAfTest, ValidInputs)
{
    srand(12345);
    fill_random_input(M, N);
    generate_ref_output(M, N);

    EXPECT_EQ(qhl_matrix_integrate_af(input_arr, output_arr, M, N), 0);

    for (uint32_t i = 0; i < M * N; ++i)
        EXPECT_LE(std::fabs(output_arr[i] - ref_output[i]), TOLERANCE)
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
    std::cout << "No scalar kernel supported for qhl_matrix_integrate_af\n";
    return 0;
#endif
}
