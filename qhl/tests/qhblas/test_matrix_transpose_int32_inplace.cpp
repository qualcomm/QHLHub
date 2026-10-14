/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_transpose_int32_inplace.c

@brief
    Accuracy test for qhblas_hvx_matrix_transpose_int32_inplace (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <iostream>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_matrix_transpose_int32_inplace(int32_t *restrict matrix, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_transpose_int32_inplace(matrix, n);
#else
    return 0;
#endif
}

#define MAX_N 70

static int32_t inplace_mtx[MAX_N * MAX_N];
static int32_t inplace_ref[MAX_N * MAX_N];

static void fill_random_input(int32_t *arr, size_t len)
{
    for (size_t i = 0; i < len; ++i)
        arr[i] = (int32_t)(rand() % 200000) - 100000;
}

static void run_inplace(uint32_t n)
{
    fill_random_input(inplace_mtx, (size_t)n * n);
    memcpy(inplace_ref, inplace_mtx, sizeof(int32_t) * n * n);
    for (uint32_t i = 0; i < n; ++i)
        for (uint32_t j = 0; j < i; ++j) {
            int32_t tmp = inplace_ref[i * n + j];
            inplace_ref[i * n + j] = inplace_ref[j * n + i];
            inplace_ref[j * n + i] = tmp;
        }

    EXPECT_EQ(qhl_matrix_transpose_int32_inplace(inplace_mtx, n), 0);

    for (uint32_t i = 0; i < n * n; ++i)
        EXPECT_EQ(inplace_mtx[i], inplace_ref[i]) << "Mismatch at index " << i << " n=" << n;
}

TEST(MatrixTransposeInt32InPlaceTest, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_transpose_int32_inplace(nullptr,      8), -1);
    EXPECT_EQ(qhl_matrix_transpose_int32_inplace(inplace_mtx,  0), -1);
}

TEST(MatrixTransposeInt32InPlaceTest, ValidInputs)
{
    srand(54321);
    run_inplace(32);
    run_inplace(64);
    run_inplace(37);
    run_inplace(1);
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
    std::cout << "No scalar kernel supported for qhl_matrix_transpose_int32_inplace\n";
    return 0;
#endif
}
