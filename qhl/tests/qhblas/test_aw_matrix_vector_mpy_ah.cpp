/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_aw_matrix_vector_mpy_ah.c

@brief
    Accuracy test for qhblas_hvx_aw_matrix_vector_mpy_ah (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_aw_matrix_vector_mpy_ah(int16_t *input_matrix, int16_t *input_vector,
                                            int32_t *output, uint32_t m, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_aw_matrix_vector_mpy_ah(input_matrix, input_vector, output, m, n);
#else
    return 0;
#endif
}

#define M 100
#define N 100

static const int16_t ranges[][2] = {
    { INT16_MIN, -100       },
    { -100,       100       },
    {  100,  INT16_MAX      }
};

static int16_t input_arr1[M * N];
static int16_t input_arr2[M];
static int32_t output[N];
static int32_t ref_output[N];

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

static void generate_ref_output(uint32_t m)
{
    memset(ref_output, 0, sizeof(int32_t) * N);
    for (size_t i = 0; i < N; ++i) {
        for (size_t j = 0; j < m; ++j)
            ref_output[i] += (int32_t)input_arr1[i * m + j] * (int32_t)input_arr2[j];
        ref_output[i] <<= 1;
    }
}

TEST(AwMatrixVectorMpyAhTest, InvalidInputs)
{
    EXPECT_EQ(qhl_aw_matrix_vector_mpy_ah(nullptr,    input_arr2, output,  M, N), -1);
    EXPECT_EQ(qhl_aw_matrix_vector_mpy_ah(input_arr1, nullptr,    output,  M, N), -1);
    EXPECT_EQ(qhl_aw_matrix_vector_mpy_ah(input_arr1, input_arr2, nullptr, M, N), -1);
    EXPECT_EQ(qhl_aw_matrix_vector_mpy_ah(input_arr1, input_arr2, output,  0, N), -1);
    EXPECT_EQ(qhl_aw_matrix_vector_mpy_ah(input_arr1, input_arr2, output,  M, 0), -1);
    EXPECT_EQ(qhl_aw_matrix_vector_mpy_ah(nullptr,    nullptr,    nullptr, M, N), -1);
}

TEST(AwMatrixVectorMpyAhTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr1, M * N);
    fill_random_input(input_arr2, M);

    for (uint32_t m = 1; m <= M; ++m) {
        generate_ref_output(m);
        memset(output, 0, sizeof(output));

        EXPECT_EQ(qhl_aw_matrix_vector_mpy_ah(input_arr1, input_arr2, output, m, N), 0)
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
    std::cout << "No scalar kernel supported for qhl_aw_matrix_vector_mpy_ah\n";
    return 0;
#endif
}
