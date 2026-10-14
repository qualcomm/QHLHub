/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_vector_mpy_ahf.c

@brief
    Accuracy test for qhblas_hvx_matrix_vector_mpy_ahf (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_matrix_vector_mpy_ahf(__fp16 *input_matrix, __fp16 *input_vector,
                                          __fp16 *output, uint32_t m, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_vector_mpy_ahf(input_matrix, input_vector, output, m, n);
#else
    return 0;
#endif
}

#define M 100
#define N 100

static const float ranges[][2] = {
    { -1.0f,   -0.001f },
    { -0.001f,  -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static __fp16 input_matrix[M * N];
static __fp16 input_vector[M];
static __fp16 output_arr[N];
static float  ref_output[N];

static void fill_random_fp16(__fp16 *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        arr[i] = static_cast<__fp16>(lo + (static_cast<double>(rand()) /
                                           static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

static void generate_ref_output(uint32_t m, uint32_t n)
{
    memset(ref_output, 0, sizeof(float) * n);
    for (uint32_t i = 0; i < n; ++i)
        for (uint32_t j = 0; j < m; ++j)
            ref_output[i] += static_cast<float>(input_matrix[i * m + j]) *
                             static_cast<float>(input_vector[j]);
}

TEST(MatrixVectorMpyAhfTest, InvalidInputs)
{
    srand(12345);
    fill_random_fp16(input_matrix, M * N);
    fill_random_fp16(input_vector, M);

    EXPECT_EQ(qhl_matrix_vector_mpy_ahf(input_matrix, input_vector, output_arr,  0, N), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_ahf(input_matrix, input_vector, output_arr,  M, 0), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_ahf(input_matrix, input_vector, output_arr,  0, 0), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_ahf(input_matrix, input_vector, nullptr,     M, N), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_ahf(input_matrix, nullptr,      output_arr,  M, N), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_ahf(nullptr,      input_vector, output_arr,  M, N), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_ahf(nullptr,      nullptr,      nullptr,     0, 0), -1);
}

TEST(MatrixVectorMpyAhfTest, ValidInputs)
{
    const uint32_t m_sizes[] = {1, 32, 64, M};
    const size_t   num_sizes = sizeof(m_sizes) / sizeof(m_sizes[0]);

    srand(12345);
    fill_random_fp16(input_matrix, M * N);
    fill_random_fp16(input_vector, M);

    for (size_t s = 0; s < num_sizes; ++s) {
        const uint32_t m = m_sizes[s];

        memset(output_arr, 0, sizeof(__fp16) * N);
        generate_ref_output(m, N);

        EXPECT_EQ(qhl_matrix_vector_mpy_ahf(input_matrix, input_vector, output_arr, m, N), 0);

        for (uint32_t i = 0; i < N; ++i)
            EXPECT_NEAR(static_cast<float>(output_arr[i]), ref_output[i], 0.3f)
                << "Mismatch at row " << i << " (m=" << m << ")";
    }
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
  #if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79
    return RUN_ALL_TESTS();
  #else
    std::cout << "HVX float not supported for this architecture\n";
    return 0;
  #endif
#else
    std::cout << "No scalar kernel supported for qhl_matrix_vector_mpy_ahf\n";
    return 0;
#endif
}
