/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_transpose_int32_outofplace.c

@brief
    Accuracy test for qhblas_hvx_matrix_transpose_int32_outofplace (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <iostream>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_matrix_transpose_int32_outofplace(int32_t *restrict input_matrix,
                                                       int32_t *restrict output_matrix,
                                                       uint32_t m, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_transpose_int32_outofplace(input_matrix, output_matrix, m, n);
#else
    return 0;
#endif
}

#define MAX_M 70
#define MAX_N 70

static int32_t input_mtx[MAX_M * MAX_N];
static int32_t output_mtx[MAX_M * MAX_N];
static int32_t ref_output[MAX_M * MAX_N];

static void fill_random_input(int32_t *arr, size_t len)
{
    for (size_t i = 0; i < len; ++i)
        arr[i] = (int32_t)(rand() % 200000) - 100000;
}

static void generate_ref_output(uint32_t m, uint32_t n)
{
    for (uint32_t i = 0; i < m; ++i)
        for (uint32_t j = 0; j < n; ++j)
            ref_output[j * m + i] = input_mtx[i * n + j];
}

static void run_outofplace(uint32_t m, uint32_t n)
{
    fill_random_input(input_mtx, (size_t)m * n);
    generate_ref_output(m, n);

    EXPECT_EQ(qhl_matrix_transpose_int32_outofplace(input_mtx, output_mtx, m, n), 0);

    for (uint32_t i = 0; i < m * n; ++i)
        EXPECT_EQ(output_mtx[i], ref_output[i]) << "Mismatch at index " << i << " m=" << m << " n=" << n;
}

TEST(MatrixTransposeInt32OutOfPlaceTest, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_transpose_int32_outofplace(nullptr,   output_mtx, 8, 8), -1);
    EXPECT_EQ(qhl_matrix_transpose_int32_outofplace(input_mtx, nullptr,    8, 8), -1);
    EXPECT_EQ(qhl_matrix_transpose_int32_outofplace(input_mtx, output_mtx, 0, 8), -1);
    EXPECT_EQ(qhl_matrix_transpose_int32_outofplace(input_mtx, output_mtx, 8, 0), -1);
}

TEST(MatrixTransposeInt32OutOfPlaceTest, ValidInputs)
{
    srand(12345);
    run_outofplace(32, 32);
    run_outofplace(64, 64);
    run_outofplace(17, 40);
    run_outofplace(40, 17);
    run_outofplace(50, 61);
    run_outofplace(1, 20);
    run_outofplace(20, 1);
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
    std::cout << "No scalar kernel supported for qhl_matrix_transpose_int32_outofplace\n";
    return 0;
#endif
}
