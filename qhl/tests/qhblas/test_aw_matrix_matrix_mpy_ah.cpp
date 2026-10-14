/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_aw_matrix_matrix_mpy_ah.c

@brief
    Accuracy test for qhblas_hvx_aw_matrix_matrix_mpy_ah (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_aw_matrix_matrix_mpy_ah(int16_t *input_matrix1, int16_t *input_matrix2,
                                            int32_t *output, uint32_t m, uint32_t k, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_aw_matrix_matrix_mpy_ah(input_matrix1, input_matrix2, output, m, k, n);
#else
    return 0;
#endif
}

#define M      128
#define K      128
#define N      512

static const int16_t ranges[][2] = {
    { -10000, -1000 },
    {  -1000,  1000 },
    {   1000, 10000 }
};

static int16_t input_mtx1[M * K];
static int16_t input_mtx2[K * N];
static int32_t output[M * N];
static int32_t ref_output[M * N];

static void fill_random_input(int16_t *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        arr[i] = static_cast<int16_t>(lo + (static_cast<double>(rand()) /
                                            static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

static inline void sat32(int64_t *v)
{
    if (*v > INT32_MAX) *v = INT32_MAX;
    if (*v < INT32_MIN) *v = INT32_MIN;
}

static void generate_ref_output(uint32_t n)
{
    int64_t result = 0;
    for (size_t i = 0; i < M; ++i) {
        for (size_t j = 0; j < n; ++j) {
            result = 0;
            for (size_t k = 0; k < K; ++k) {
                result = (int64_t)input_mtx1[i * K + k] * (int64_t)input_mtx2[k * n + j];
                result <<= 1;
                result = ref_output[i * n + j] + result;
                sat32(&result);
                ref_output[i * n + j] = result;
            }
        }
    }
}

TEST(AwMatrixMatrixMpyAhTest, InvalidInputs)
{
    EXPECT_EQ(qhl_aw_matrix_matrix_mpy_ah(nullptr,    nullptr,    nullptr, 0, 0, 0), -1);
    EXPECT_EQ(qhl_aw_matrix_matrix_mpy_ah(nullptr,    nullptr,    nullptr, M, K, 1), -1);
    EXPECT_EQ(qhl_aw_matrix_matrix_mpy_ah(nullptr,    input_mtx2, output,  M, K, 1), -1);
    EXPECT_EQ(qhl_aw_matrix_matrix_mpy_ah(input_mtx1, nullptr,    output,  M, K, 1), -1);
    EXPECT_EQ(qhl_aw_matrix_matrix_mpy_ah(input_mtx1, input_mtx2, nullptr, M, K, 1), -1);
    EXPECT_EQ(qhl_aw_matrix_matrix_mpy_ah(input_mtx1, input_mtx2, output,  0, K, 1), -1);
    EXPECT_EQ(qhl_aw_matrix_matrix_mpy_ah(input_mtx1, input_mtx2, output,  M, 0, 1), -1);
    EXPECT_EQ(qhl_aw_matrix_matrix_mpy_ah(input_mtx1, input_mtx2, output,  M, K, 0), -1);
}

TEST(AwMatrixMatrixMpyAhTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_mtx1, M * K);
    fill_random_input(input_mtx2, K * N);

    memset(output,     0, sizeof(int32_t) * M * N);
    memset(ref_output, 0, sizeof(int32_t) * M * N);
    generate_ref_output(N);

    EXPECT_EQ(qhl_aw_matrix_matrix_mpy_ah(input_mtx1, input_mtx2, output, M, K, N), 0);

    for (uint32_t i = 0; i < M * N; ++i)
        EXPECT_EQ(output[i], ref_output[i])
            << "Mismatch at index " << i << " (row=" << (i/N) << " col=" << (i%N) << ")";
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_aw_matrix_matrix_mpy_ah\n";
    return 0;
#endif
}
