/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_matrix_mpy_ahf.c

@brief
    Accuracy test for qhblas_hvx_matrix_matrix_mpy_ahf (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_matrix_matrix_mpy_ahf(__fp16 *input_matrix1, __fp16 *input_matrix2,
                                          __fp16 *output, uint32_t m, uint32_t k, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_matrix_mpy_ahf(input_matrix1, input_matrix2, output, m, k, n);
#else
    return 0;
#endif
}

#define M         128
#define K         128
#define N         512
#define TOLERANCE 0.3f

static const float ranges[][2] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static __fp16 input_mtx1[M * K];
static __fp16 input_mtx2[K * N];
static __fp16 output_mtx[M * N];
static float  ref_output[M * N];

static void fill_random_input(__fp16 *buf, uint32_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (uint32_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        buf[i] = static_cast<__fp16>(lo + (static_cast<double>(rand()) /
                                           static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

static void generate_ref_output(uint32_t n)
{
    memset(ref_output, 0, sizeof(float) * M * n);
    for (uint32_t i = 0; i < M; ++i)
        for (uint32_t j = 0; j < n; ++j) {
            float acc = 0.0f;
            for (uint32_t k = 0; k < K; ++k)
                acc += static_cast<float>(input_mtx1[i * K + k]) *
                       static_cast<float>(input_mtx2[k * n + j]);
            ref_output[i * n + j] = acc;
        }
}

TEST(MatrixMatrixMpyAhfTest, InvalidInputs)
{
    srand(12345);
    fill_random_input(input_mtx1, M * K);
    fill_random_input(input_mtx2, K * N);

    EXPECT_EQ(qhl_matrix_matrix_mpy_ahf(nullptr,    nullptr,    nullptr,    0, 0, 0), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_ahf(nullptr,    nullptr,    nullptr,    M, K, 1), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_ahf(nullptr,    input_mtx2, output_mtx, M, K, 1), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_ahf(input_mtx1, nullptr,    output_mtx, M, K, 1), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_ahf(input_mtx1, input_mtx2, nullptr,    M, K, 1), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_ahf(input_mtx1, input_mtx2, output_mtx, 0, K, 1), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_ahf(input_mtx1, input_mtx2, output_mtx, M, 0, 1), -1);
    EXPECT_EQ(qhl_matrix_matrix_mpy_ahf(input_mtx1, input_mtx2, output_mtx, M, K, 0), -1);
}

TEST(MatrixMatrixMpyAhfTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_mtx1, M * K);
    fill_random_input(input_mtx2, K * N);

    memset(output_mtx, 0, sizeof(__fp16) * M * N);
    generate_ref_output(N);

    EXPECT_EQ(qhl_matrix_matrix_mpy_ahf(input_mtx1, input_mtx2, output_mtx, M, K, N), 0);

    for (uint32_t i = 0; i < M * N; ++i)
        EXPECT_LE(std::fabs(ref_output[i] - static_cast<float>(output_mtx[i])), TOLERANCE)
            << "Mismatch at index " << i;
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
    std::cout << "No scalar kernel supported for qhl_matrix_matrix_mpy_ahf\n";
    return 0;
#endif
}
