/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_matrix_mpy_ab.c

@brief
    Accuracy test for qhblas_hvx_matrix_matrix_mpy_ab (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_matrix_matrix_mpy_ab(int8_t *input_matrix1, int8_t *input_matrix2,
                                         int8_t *output, uint32_t m, uint32_t k, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_matrix_mpy_ab(input_matrix1, input_matrix2, output, m, k, n);
#else
    return 0;
#endif
}

#define M      128
#define K      128
#define N      512

static const int8_t ranges[][2] = {
    { -100, -10 },
    {  -10,  10 },
    {   10, 100 }
};

static int8_t input_mtx1[M * K];
static int8_t input_mtx2[K * N];
static int8_t output[M * N];
static int8_t ref_output[M * N];

static void fill_random_input(int8_t *buf, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        buf[i] = static_cast<int8_t>(lo + (static_cast<double>(rand()) /
                                           static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

static inline void sat8(int16_t *number)
{
    if (*number > INT8_MAX) *number = INT8_MAX;
    if (*number < INT8_MIN) *number = INT8_MIN;
}

static void generate_ref_output(uint32_t n)
{
    int16_t result = 0;
    for (size_t i = 0; i < M; ++i) {
        for (size_t j = 0; j < n; ++j) {
            for (size_t k = 0; k < K; ++k)
                result += (int16_t)input_mtx1[i * K + k] * (int16_t)input_mtx2[k * n + j];
            result >>= 7;
            sat8(&result);
            ref_output[i * n + j] = result;
            result = 0;
        }
    }
}

TEST(MatrixMatrixMpyAbTest, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_matrix_mpy_ab(nullptr,      input_mtx2, output,  M, K, 1), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_ab(input_mtx1,   nullptr,    output,  M, K, 1), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_ab(input_mtx1,   input_mtx2, nullptr, M, K, 1), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_ab(input_mtx1,   input_mtx2, output,  0, K, 1), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_ab(input_mtx1,   input_mtx2, output,  M, 0, 1), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_ab(input_mtx1,   input_mtx2, output,  M, K, 0), -1);
}

TEST(MatrixMatrixMpyAbTest, ValidSizes)
{
    srand(12345);
    fill_random_input(input_mtx1, M * K);
    fill_random_input(input_mtx2, K * N);

    uint32_t n = N;
    generate_ref_output(n);
    memset(output, 0, M * n * sizeof(int8_t));  

    EXPECT_EQ(qhl_matrix_matrix_mpy_ab(input_mtx1, input_mtx2, output, M, K, n), 0)
        << "n = " << n;

    for (uint32_t j = 0; j < M * n; ++j)
        EXPECT_EQ(output[j], ref_output[j]) << "Mismatch at index " << j << " n=" << n;

    memset(ref_output, 0, M * n * sizeof(int8_t));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_matrix_matrix_mpy_ab\n";
    return 0;
#endif
}

