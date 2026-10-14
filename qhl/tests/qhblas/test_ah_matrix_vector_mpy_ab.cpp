/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_ah_matrix_vector_mpy_ab.c

@brief
    Accuracy test for qhblas_hvx_ah_matrix_vector_mpy_ab (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif
#define M 100
#define N 100

static const int8_t ranges[][2] = {
    {INT8_MIN, -100},
    {-100, 100},
    {100, INT8_MAX}
};

static int32_t qhl_ah_matrix_vector_mpy_ab(int8_t  *input_matrix,
    int8_t  *input_vector,
    int16_t *output,
    uint32_t m,
    uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_ah_matrix_vector_mpy_ab(input_matrix, input_vector, output, m, n);
#else
    return 0;
#endif
}

static void fill_random_input(int8_t *arr, uint32_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (uint32_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        arr[i] = static_cast<int8_t>(lo + (static_cast<double>(rand()) /
                                           static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

static void generate_ref_output(const int8_t *mat, const int8_t *vec,
                                int16_t *ref, uint32_t rows, uint32_t cols)
{
    for (uint32_t i = 0; i < cols; ++i) {
        int32_t acc = 0;
        for (uint32_t j = 0; j < rows; ++j)
            acc += static_cast<int32_t>(mat[i * rows + j]) *
                   static_cast<int32_t>(vec[j]);
        acc <<= 1;
        ref[i] = static_cast<int16_t>(acc);
    }
}

static int8_t  input_mat[M * N];
static int8_t  input_vec[M];
static int16_t output[N];
static int16_t ref_output[N];

TEST(AhMatrixVectorMpyAbTest, InvalidInputs)
{
    srand(12345);
    fill_random_input(input_mat, M * N);
    fill_random_input(input_vec, M);

    EXPECT_EQ(qhl_ah_matrix_vector_mpy_ab(nullptr,    input_vec, output,  M, N), -1);
    EXPECT_EQ(qhl_ah_matrix_vector_mpy_ab(input_mat,  nullptr,   output,  M, N), -1);
    EXPECT_EQ(qhl_ah_matrix_vector_mpy_ab(input_mat,  input_vec, nullptr, M, N), -1);
    EXPECT_EQ(qhl_ah_matrix_vector_mpy_ab(input_mat,  input_vec, output,  0, N), -1);
    EXPECT_EQ(qhl_ah_matrix_vector_mpy_ab(input_mat,  input_vec, output,  M, 0), -1);
    EXPECT_EQ(qhl_ah_matrix_vector_mpy_ab(nullptr,    nullptr,   nullptr, M, N), -1);
    EXPECT_EQ(qhl_ah_matrix_vector_mpy_ab(nullptr,    nullptr,   nullptr, 0, 0), -1);
}

TEST(AhMatrixVectorMpyAbTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_mat, M * N);
    fill_random_input(input_vec, M);

    memset(ref_output, 0, sizeof(ref_output));
    generate_ref_output(input_mat, input_vec, ref_output, M, N);

    qhl_ah_matrix_vector_mpy_ab(input_mat, input_vec, output, M, N);

    for (uint32_t i = 0; i < N; ++i)
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at column " << i;
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
	#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
	#else
	std::cout<<"No scalar kernel supported for qhl_ah_matrix_vector_mpy_ab\n";
	return 0;
    #endif
}
