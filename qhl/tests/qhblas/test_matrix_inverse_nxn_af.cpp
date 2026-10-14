/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_inverse_nxn_af.c

@brief
    Accuracy test for qhblas_hvx_matrix_inverse_nxn_af (vector) function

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

static int32_t qhl_matrix_inverse_nxn_af(float *restrict input_matrix, float *restrict output_matrix,
                                          float *restrict scratch, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_inverse_nxn_af(input_matrix, output_matrix, scratch, n);
#else
    return 0;
#endif
}

#define N              8
#define ABS_TOLERANCE  1e-4f
#define ID_TOLERANCE   1e-3f

static float input_mtx[N * N];
static float output_mtx[N * N];
static float scratch[N * (2 * N)];
static float ref_output[N * N];
static float product[N * N];

static void fill_diagonally_dominant(uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        float row_sum = 0.0f;
        for (uint32_t j = 0; j < n; ++j) {
            float v = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
            input_mtx[i * n + j] = v;
            row_sum += std::fabs(v);
        }
        input_mtx[i * n + i] = row_sum + (float)(n + 10);
    }
}

/* Gauss-Jordan reference on a separate augmented buffer, independent of the
 * HVX implementation's own scratch layout. */
static void generate_ref_output(uint32_t n)
{
    static float aug[N * (2 * N)];
    uint32_t n2 = 2 * n;

    for (uint32_t i = 0; i < n; ++i) {
        for (uint32_t j = 0; j < n; ++j)
            aug[i * n2 + j] = input_mtx[i * n + j];
        for (uint32_t j = 0; j < n; ++j)
            aug[i * n2 + n + j] = (i == j) ? 1.0f : 0.0f;
    }

    for (uint32_t p = 0; p < n; ++p) {
        float pivot = aug[p * n2 + p];
        for (uint32_t j = 0; j < n2; ++j)
            aug[p * n2 + j] /= pivot;
        for (uint32_t r = 0; r < n; ++r) {
            if (r == p) continue;
            float factor = aug[r * n2 + p];
            for (uint32_t j = 0; j < n2; ++j)
                aug[r * n2 + j] -= factor * aug[p * n2 + j];
        }
    }

    for (uint32_t i = 0; i < n; ++i)
        for (uint32_t j = 0; j < n; ++j)
            ref_output[i * n + j] = aug[i * n2 + n + j];
}

static void multiply(const float *A, const float *B, float *C, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i)
        for (uint32_t j = 0; j < n; ++j) {
            float sum = 0.0f;
            for (uint32_t k = 0; k < n; ++k)
                sum += A[i * n + k] * B[k * n + j];
            C[i * n + j] = sum;
        }
}

TEST(MatrixInverseNxnAfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_inverse_nxn_af(nullptr,    output_mtx, scratch, N), -1);
    EXPECT_EQ(qhl_matrix_inverse_nxn_af(input_mtx,  nullptr,    scratch, N), -1);
    EXPECT_EQ(qhl_matrix_inverse_nxn_af(input_mtx,  output_mtx, nullptr, N), -1);
    EXPECT_EQ(qhl_matrix_inverse_nxn_af(input_mtx,  output_mtx, scratch, 0), -1);
}

TEST(MatrixInverseNxnAfTest, ValidInputs)
{
    srand(12345);
    fill_diagonally_dominant(N);
    generate_ref_output(N);

    EXPECT_EQ(qhl_matrix_inverse_nxn_af(input_mtx, output_mtx, scratch, N), 0);

    for (uint32_t i = 0; i < N * N; ++i)
        EXPECT_NEAR(output_mtx[i], ref_output[i], ABS_TOLERANCE) << "Mismatch at index " << i;

    multiply(input_mtx, output_mtx, product, N);
    for (uint32_t i = 0; i < N; ++i)
        for (uint32_t j = 0; j < N; ++j) {
            float expected = (i == j) ? 1.0f : 0.0f;
            EXPECT_NEAR(product[i * N + j], expected, ID_TOLERANCE)
                << "Identity mismatch at (" << i << "," << j << ")";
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
    std::cout << "No scalar kernel supported for qhl_matrix_inverse_nxn_af\n";
    return 0;
#endif
}
