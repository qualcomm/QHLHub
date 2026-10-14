/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_cholesky_decomposition_aw.c

@brief
    Accuracy test for qhblas_hvx_cholesky_decomposition_aw (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include "qhmath.h"

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_cholesky_decomposition_aw(int32_t *restrict input_matrix,
                                              int32_t *restrict output, uint32_t m) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_cholesky_decomposition_aw(input_matrix, output, m);
#else
    return 0;
#endif
}

#define M      300

static int32_t input_buf[M * M];
static int32_t output_buf[M * M];
static int32_t ref_buf[M * M];

static void fill_random_input(uint32_t m)
{
    const int32_t lo = 100000, hi = 900000;
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j < m; ++j) {
            if (j <= i) {
                int32_t rnd = static_cast<int32_t>(lo + (hi - lo) *
                              (static_cast<float>(rand()) / static_cast<float>(RAND_MAX)));
                if (j == i) rnd *= static_cast<int32_t>(i + m);
                input_buf[i * m + j] = rnd;
                input_buf[j * m + i] = rnd;
            }
        }
    }
}

static int32_t dotprod(const int32_t *a, const int32_t *b, uint32_t begin, uint32_t end)
{
    int32_t sum = 0;
    for (uint32_t i = begin; i < end; ++i) {
        int32_t mpy = static_cast<int32_t>(
            ((int64_t)a[i] * (int64_t)b[i] + 0x40000000LL) >> 31);
        sum += (mpy == static_cast<int32_t>(0x80000000) ? 0x7fffffff : mpy);
    }
    return sum;
}

static void generate_ref_output(uint32_t m)
{
    memcpy(ref_buf, input_buf, m * m * sizeof(int32_t));
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j <= i; ++j) {
            int32_t sum = dotprod(&ref_buf[i * m], &ref_buf[j * m], 0, j);
            float fsum;
            if (i == j) {
                sum = input_buf[i * m + i] - sum;
                fsum = (float)sum / (float)2147483648UL;
                fsum = (float)sqrtf(fsum) * (float)2147483648UL;
                ref_buf[i * m + j] = (int32_t)fsum;
            } else {
                sum = input_buf[i * m + j] - sum;
                fsum = (float)sum / (float)2147483648UL;
                fsum = fsum / ((float)ref_buf[j * m + j] / (float)2147483648UL);
                fsum *= 2147483648UL;
                ref_buf[i * m + j] = (int32_t)fsum;
            }
        }
    }
}

TEST(CholeskyDecompositionAwTest, InvalidInputs)
{
    EXPECT_EQ(qhl_cholesky_decomposition_aw(nullptr,   output_buf, 5), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_aw(input_buf, nullptr,    5), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_aw(nullptr,   nullptr,    5), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_aw(input_buf, output_buf, 0), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_aw(nullptr,   nullptr,    0), -1);
}

TEST(CholeskyDecompositionAwTest, ValidInputs)
{
    srand(12345);
    memset(input_buf,  0, sizeof(int32_t) * M * M);
    memset(output_buf, 0, sizeof(int32_t) * M * M);
    memset(ref_buf,    0, sizeof(int32_t) * M * M);

    fill_random_input(M);
    generate_ref_output(M);

    EXPECT_EQ(qhl_cholesky_decomposition_aw(input_buf, output_buf, M), 0);

    for (uint32_t r = 0; r < M; ++r)
        for (uint32_t c = 0; c <= r; ++c) {
            uint32_t idx = r * M + c;
            EXPECT_EQ(output_buf[idx], ref_buf[idx])
                << "Mismatch at (row=" << r << " col=" << c << ")";
        }
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_cholesky_decomposition_aw\n";
    return 0;
#endif
}
