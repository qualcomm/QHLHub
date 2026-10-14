/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_vector_mpy_aw.c

@brief
    Accuracy test for qhblas_hvx_matrix_vector_mpy_aw (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_matrix_vector_mpy_aw(int32_t *input_matrix, int32_t *input_vector,
                                         int32_t *output, uint32_t m, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_vector_mpy_aw(input_matrix, input_vector, output, m, n);
#else
    return 0;
#endif
}

#define M 100
#define N 100

static const int32_t ranges[][2] = {
    { -200000, -10000 },
    {  -10000,  -1000 },
    {   -1000,   1000 },
    {    1000,  10000 },
    {   10000, 200000 }
};

static int32_t input_arr1[M * N];
static int32_t input_arr2[M];
static int32_t output[N];
static int32_t ref_output[N];

static void fill_random_input(int32_t *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        arr[i] = static_cast<int32_t>(lo + (static_cast<double>(rand()) /
                                            static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

static void generate_ref_output(uint32_t m)
{
    memset(ref_output, 0, sizeof(int32_t) * N);
    for (size_t i = 0; i < N; ++i)
        for (size_t j = 0; j < m; ++j)
            ref_output[i] += (int32_t)(((int64_t)input_arr1[i * m + j] *
                                        (int64_t)input_arr2[j] + 0x40000000) >> 31);
}

TEST(MatrixVectorMpyAwTest, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_vector_mpy_aw(nullptr,     input_arr2, output,  M, N), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_aw(input_arr1,  nullptr,    output,  M, N), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_aw(input_arr1,  input_arr2, nullptr, M, N), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_aw(input_arr1,  input_arr2, output,  0, N), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_aw(input_arr1,  input_arr2, output,  M, 0), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_aw(nullptr,     nullptr,    nullptr, M, N), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_aw(nullptr,     nullptr,    nullptr, 0, 0), -1);
}

TEST(MatrixVectorMpyAwTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr1, M * N);
    fill_random_input(input_arr2, M);

    for (uint32_t m = 1; m <= M; ++m) {
        generate_ref_output(m);
        memset(output, 0, sizeof(output));

        EXPECT_EQ(qhl_matrix_vector_mpy_aw(input_arr1, input_arr2, output, m, N), 0)
            << "m=" << m;

        for (uint32_t j = 0; j < N; ++j)
            EXPECT_EQ(output[j], ref_output[j])
                << "Mismatch at column " << j << " m=" << m;
    }
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_matrix_vector_mpy_aw\n";
    return 0;
#endif
}
