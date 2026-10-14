/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file test_ah_matrix_integrate_ab.cpp
@brief Accuracy test for qhblas_hvx_ah_matrix_integrate_ab (vector).
=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <vector>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif


#define M      128
#define N      200

static int8_t  input_arr[M * N];
static int16_t output[M * N];
static int16_t ref_output[M * N];

static int32_t qhl_ah_matrix_integrate_ab(int8_t  *input,
    int16_t *output,
    uint32_t m,
    uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_ah_matrix_integrate_ab(input, output, m, n);
#else
    return 0;
#endif
}

static void fill_random_input(int8_t *data, uint32_t m, uint32_t n)
{
    for (uint32_t i = 0; i < m * n; ++i) {
        int8_t sign = (rand() % 2 == 0) ? 1 : -1;
        data[i] = static_cast<int8_t>(sign * (rand() & 0x7f));
    }
}

static void generate_ref_output(const int8_t *in, int16_t *ref,
                                uint32_t m, uint32_t n)
{
    int16_t sum = 0;
    for (uint32_t j = 0; j < n; ++j) {
        sum += static_cast<int16_t>(in[j]);
        ref[j] = sum;
    }
    for (uint32_t i = 1; i < m; ++i) {
        sum = 0;
        for (uint32_t j = 0; j < n; ++j) {
            sum += static_cast<int16_t>(in[i * n + j]);
            ref[i * n + j] = static_cast<int16_t>(sum + ref[(i - 1) * n + j]);
        }
    }
}

TEST(AhMatrixIntegrateAbTest, InvalidInputs)
{
    EXPECT_EQ(qhl_ah_matrix_integrate_ab(nullptr,    output,     M, N), -1);
    EXPECT_EQ(qhl_ah_matrix_integrate_ab(input_arr,  nullptr,    M, N), -1);
    EXPECT_EQ(qhl_ah_matrix_integrate_ab(nullptr,    nullptr,    M, N), -1);
    EXPECT_EQ(qhl_ah_matrix_integrate_ab(input_arr,  output,     0, N), -1);
    EXPECT_EQ(qhl_ah_matrix_integrate_ab(input_arr,  output,     M, 0), -1);
    EXPECT_EQ(qhl_ah_matrix_integrate_ab(input_arr,  output,     0, 0), -1);
}

TEST(AhMatrixIntegrateAbTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr, M, N);
    generate_ref_output(input_arr, ref_output, M, N);

    EXPECT_EQ(qhl_ah_matrix_integrate_ab(input_arr, output, M, N), 0);

    for (size_t i = 0; i < static_cast<size_t>(M) * N; ++i)
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
	#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
	#else
	std::cout<<"No scalar kernel supported for qhl_ah_matrix_integrate_ab\n";
	return 0;
	#endif
}
