/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_ah_matrix_matrix_mpy_ab.c

@brief
    Accuracy test for qhblas_hvx_ah_matrix_matrix_mpy_ab (vector) function

=============================================================================**/

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

#define M      128
#define K      128
#define N      512

static int8_t  input_mtx1[M * K];
static int8_t  input_mtx2[K * N];
static int16_t output[M * N];
static int16_t ref_output[M * N];

static const int8_t ranges[][2] = {
    { -100, -10 },
    {  -10,  10 },
    {   10, 100 }
};

static int32_t qhl_ah_matrix_matrix_mpy_ab(int8_t  *input_matrix1,
    int8_t  *input_matrix2,
    int16_t *output,
    uint32_t m,
    uint32_t k,
    uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_ah_matrix_matrix_mpy_ab(input_matrix1, input_matrix2, output,m ,k, n);
#else
    return 0;
#endif
}

static void fill_random_input(int8_t *buf, uint32_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (uint32_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        buf[i] = static_cast<int8_t>(lo + (static_cast<double>(rand()) /
                                           static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

static inline void sat16(int32_t *v)
{
    if (*v > INT16_MAX) *v = INT16_MAX;
    if (*v < INT16_MIN) *v = INT16_MIN;
}

static void generate_ref_output(const int8_t *mtx1, const int8_t *mtx2,
                                int16_t *ref, uint32_t n)
{
    for (uint32_t i = 0; i < M; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            int32_t acc = 0;
            for (uint32_t k = 0; k < K; ++k) {
                int32_t prod = static_cast<int32_t>(mtx1[i * K + k]) *
                               static_cast<int32_t>(mtx2[k * n + j]);
                prod <<= 1;
                acc += prod;
                sat16(&acc);
            }
            ref[i * n + j] = static_cast<int16_t>(acc);
        }
    }
}

TEST(AhMatrixMatrixMpyAbTest, InvalidInputs)
{
    srand(12345);
    fill_random_input(input_mtx1, M * K);
    fill_random_input(input_mtx2, K * N);

    EXPECT_EQ(qhl_ah_matrix_matrix_mpy_ab(nullptr,    nullptr,    nullptr, 0, 0, 0),    -1);
    EXPECT_EQ(qhl_ah_matrix_matrix_mpy_ab(nullptr,    nullptr,    nullptr, M, K, 1),    -1);
    EXPECT_EQ(qhl_ah_matrix_matrix_mpy_ab(nullptr,    input_mtx2, output,  M, K, 1),    -1);
    EXPECT_EQ(qhl_ah_matrix_matrix_mpy_ab(input_mtx1, nullptr,    output,  M, K, 1),    -1);
    EXPECT_EQ(qhl_ah_matrix_matrix_mpy_ab(input_mtx1, input_mtx2, nullptr, M, K, 1),    -1);
    EXPECT_EQ(qhl_ah_matrix_matrix_mpy_ab(input_mtx1, input_mtx2, output,  0, K, 1),    -1);
    EXPECT_EQ(qhl_ah_matrix_matrix_mpy_ab(input_mtx1, input_mtx2, output,  M, 0, 1),    -1);
    EXPECT_EQ(qhl_ah_matrix_matrix_mpy_ab(input_mtx1, input_mtx2, output,  M, K, 0),    -1);
}

TEST(AhMatrixMatrixMpyAbTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_mtx1, M * K);
    fill_random_input(input_mtx2, K * N);

    memset(output,     0, sizeof(int16_t) * M * N);
    memset(ref_output, 0, sizeof(int16_t) * M * N);

    generate_ref_output(input_mtx1, input_mtx2, ref_output, N);

    EXPECT_EQ(qhl_ah_matrix_matrix_mpy_ab(input_mtx1, input_mtx2, output, M, K, N), 0);

    for (uint32_t i = 0; i < M * N; ++i)
        EXPECT_EQ(output[i], ref_output[i])
            << "Mismatch at index " << i
            << " (row=" << (i / N) << " col=" << (i % N) << ")";
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    #if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
	#else
	std::cout<<"No scalar kernel supported for qhl_ah_matrix_matrix_mpy_ab\n";
	return 0;
    #endif
}
