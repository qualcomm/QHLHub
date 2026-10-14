/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_cholesky_decomposition_ah.c

@brief
    Accuracy test for qhblas_hvx_cholesky_decomposition_ah (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "qhmath.h"

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_cholesky_decomposition_ah(int16_t *restrict input_matrix,
                                              int16_t *restrict output, uint32_t m) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_cholesky_decomposition_ah(input_matrix, output, m);
#else
    return 0;
#endif
}

#define M      300

static int16_t input_buf[M * M];
static int16_t output_buf[M * M];
static int16_t ref_buf[M * M];

static void fill_random_input(uint32_t m)
{
    const int16_t lo = 10, hi = 90;
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j < m; ++j) {
            if (j <= i) {
                int16_t rnd = static_cast<int16_t>(lo + (hi - lo) *
                              (static_cast<float>(rand()) / static_cast<float>(RAND_MAX)));
                if (j == i)
                    rnd = static_cast<int16_t>(rnd * (i + m * 10));
                input_buf[i * m + j] = rnd;
                input_buf[j * m + i] = rnd;
            }
        }
    }
}

static int32_t dotprod(const int16_t *a, const int16_t *b, uint32_t begin, uint32_t end)
{
    int32_t sum = 0;
    for (uint32_t i = begin; i < end; ++i)
        sum += (int32_t)a[i] * (int32_t)b[i];
    return sum << 1;
}

static void generate_ref_output(uint32_t m)
{
    int32_t sum = 0;
    float float_sum = 0;
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j <= i; ++j) {
            sum = dotprod(&ref_buf[i * m], &ref_buf[j * m], 0, j);
            sum >>= 16;
            if (i == j) {
                sum = input_buf[i * m + i] - sum;
                float_sum = (float)sum / (float)32768;
                float_sum = (float)sqrtf(float_sum) * (float)32768;
                ref_buf[i * m + j] = (int16_t)float_sum;
            } else {
                sum = input_buf[i * m + j] - sum;
                float_sum = (float)sum / (float)32768;
                float_sum = float_sum / ((float)ref_buf[j * m + j] / (float)32768);
                float_sum *= 32768;
                ref_buf[i * m + j] = (int16_t)float_sum;
            }
        }
    }
}

TEST(CholeskyDecompositionAhTest, InvalidInputs)
{
    EXPECT_EQ(qhl_cholesky_decomposition_ah(nullptr,   output_buf, 5), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_ah(input_buf, nullptr,    5), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_ah(nullptr,   nullptr,    5), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_ah(input_buf, output_buf, 0), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_ah(nullptr,   nullptr,    0), -1);
}

TEST(CholeskyDecompositionAhTest, ValidInputs)
{
    srand(12345);
    memset(input_buf,  0, sizeof(int16_t) * M * M);
    memset(output_buf, 0, sizeof(int16_t) * M * M);
    memset(ref_buf,    0, sizeof(int16_t) * M * M);

    fill_random_input(M);
    generate_ref_output(M);

    EXPECT_EQ(qhl_cholesky_decomposition_ah(input_buf, output_buf, M), 0);

    for (uint32_t i = 0; i < M * M; ++i)
        EXPECT_EQ(output_buf[i], ref_buf[i]) << "Mismatch at index " << i;
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_cholesky_decomposition_ah\n";
    return 0;
#endif
}
