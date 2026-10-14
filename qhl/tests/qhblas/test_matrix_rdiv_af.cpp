/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_rdiv_af.c

@brief
    Accuracy test for qhblas_hvx_matrix_rdiv_af (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <iostream>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_matrix_rdiv_af(float *restrict input_matrix_a, float *restrict input_matrix_b,
                                   float *restrict output_matrix, float *restrict scratch,
                                   int32_t *restrict piv_scratch, uint32_t m, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_rdiv_af(input_matrix_a, input_matrix_b, output_matrix, scratch, piv_scratch, m, n);
#else
    return 0;
#endif
}

#define M         8
#define N         64
#define TOLERANCE 1e-3f

static float input_a[M * N];
static float input_b[N * N];
static float output_mtx[M * N];
static float scratch[2 * N * N + 4 * N];
static int32_t piv_scratch[N];
static float reconstructed[M * N];

static void fill_input()
{
    for (uint32_t i = 0; i < M * N; ++i)
        input_a[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);

    for (uint32_t i = 0; i < N; ++i) {
        for (uint32_t j = 0; j < N; ++j)
            input_b[i * N + j] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
        input_b[i * N + i] += 100.0f;
    }
}

static void compute_reconstruction()
{
    for (uint32_t i = 0; i < M; ++i)
        for (uint32_t j = 0; j < N; ++j) {
            float sum = 0.0f;
            for (uint32_t k = 0; k < N; ++k)
                sum += output_mtx[i * N + k] * input_b[k * N + j];
            reconstructed[i * N + j] = sum;
        }
}

TEST(MatrixRdivAfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_rdiv_af(nullptr,   input_b,  output_mtx, scratch, piv_scratch, M, N), -1);
    EXPECT_EQ(qhl_matrix_rdiv_af(input_a,   nullptr,  output_mtx, scratch, piv_scratch, M, N), -1);
    EXPECT_EQ(qhl_matrix_rdiv_af(input_a,   input_b,  nullptr,    scratch, piv_scratch, M, N), -1);
    EXPECT_EQ(qhl_matrix_rdiv_af(input_a,   input_b,  output_mtx, nullptr, piv_scratch, M, N), -1);
    EXPECT_EQ(qhl_matrix_rdiv_af(input_a,   input_b,  output_mtx, scratch, nullptr,     M, N), -1);
    EXPECT_EQ(qhl_matrix_rdiv_af(input_a,   input_b,  output_mtx, scratch, piv_scratch, 0, N), -1);
    EXPECT_EQ(qhl_matrix_rdiv_af(input_a,   input_b,  output_mtx, scratch, piv_scratch, M, 0), -1);
}

TEST(MatrixRdivAfTest, ValidInputs)
{
    srand(12345);
    fill_input();

    EXPECT_EQ(qhl_matrix_rdiv_af(input_a, input_b, output_mtx, scratch, piv_scratch, M, N), 0);

    compute_reconstruction();
    for (uint32_t i = 0; i < M * N; ++i) {
        float denom = std::fabs(input_a[i]) > 1.0f ? std::fabs(input_a[i]) : 1.0f;
        EXPECT_LT(std::fabs(reconstructed[i] - input_a[i]) / denom, TOLERANCE)
            << "Mismatch at index " << i;
    }
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
  #if __HEXAGON_ARCH__ >= 68
    return RUN_ALL_TESTS();
  #else
    std::cout << "HVX float not supported for this architecture\n";
    return 0;
  #endif
#else
    std::cout << "No scalar kernel supported for qhl_matrix_rdiv_af\n";
    return 0;
#endif
}
