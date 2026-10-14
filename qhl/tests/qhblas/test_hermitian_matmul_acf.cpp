/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_hermitian_matmul_acf.c

@brief
    Accuracy test for qhblas_hvx_hermitian_matmul_acf (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <iostream>

#if RUN_ON_HVX == 1

#include "qhblas_hvx.h"

#define complex _Complex
#define _Complex_I (0.0f+1.0fi)
#define I _Complex_I

#else
#include <complex.h>
#include "qhblas.h"
#endif

static int32_t qhl_hermitian_matmul_acf(_Complex float *restrict H, _Complex float *restrict B,
                                         _Complex float *restrict C, uint32_t m, uint32_t k, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_hermitian_matmul_acf(H, B, C, m, k, n);
#else
    return 0;
#endif
}

#define M         8
#define K         12
#define N         10
#define TOLERANCE 1e-3f

static _Complex float H_mtx[M * K];
static _Complex float B_mtx[K * N];
static _Complex float C_mtx[M * N];
static _Complex float ref_output[M * N];

static inline float cf_real(_Complex float z) { return __real__ z; }
static inline float cf_imag(_Complex float z) { return __imag__ z; }

/* H is treated as Hermitian [M x K] here purely as an MxK operand (the
 * kernel does not itself require square input); build it with a real
 * "diagonal" band and conjugate-symmetric-ish off-diagonal entries, matching
 * the upstream test's construction style. */
static void fill_input()
{
    for (uint32_t i = 0; i < M; ++i)
        for (uint32_t j = 0; j < K; ++j) {
            if (i == j) {
                float re = 1.0f + ((float)rand() / (float)RAND_MAX) * 10.0f;
                H_mtx[i * K + j] = re + 0.0f * I;
            } else {
                float re = -5.0f + 10.0f * ((float)rand() / (float)RAND_MAX);
                float im = -5.0f + 10.0f * ((float)rand() / (float)RAND_MAX);
                H_mtx[i * K + j] = re + im * I;
            }
        }

    for (uint32_t i = 0; i < K * N; ++i) {
        float re = -5.0f + 10.0f * ((float)rand() / (float)RAND_MAX);
        float im = -5.0f + 10.0f * ((float)rand() / (float)RAND_MAX);
        B_mtx[i] = re + im * I;
    }
}

static void generate_ref_output()
{
    for (uint32_t i = 0; i < M; ++i)
        for (uint32_t j = 0; j < N; ++j) {
            _Complex float sum = 0.0f + 0.0f * I;
            for (uint32_t kk = 0; kk < K; ++kk)
                sum += H_mtx[i * K + kk] * B_mtx[kk * N + j];
            ref_output[i * N + j] = sum;
        }
}

TEST(HermitianMatmulAcfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_hermitian_matmul_acf(nullptr, B_mtx,  C_mtx, M, K, N), -1);
    EXPECT_EQ(qhl_hermitian_matmul_acf(H_mtx,   nullptr, C_mtx, M, K, N), -1);
    EXPECT_EQ(qhl_hermitian_matmul_acf(H_mtx,   B_mtx,  nullptr, M, K, N), -1);
    EXPECT_EQ(qhl_hermitian_matmul_acf(H_mtx,   B_mtx,  C_mtx,   0, K, N), -1);
    EXPECT_EQ(qhl_hermitian_matmul_acf(H_mtx,   B_mtx,  C_mtx,   M, 0, N), -1);
    EXPECT_EQ(qhl_hermitian_matmul_acf(H_mtx,   B_mtx,  C_mtx,   M, K, 0), -1);
}

TEST(HermitianMatmulAcfTest, ValidInputs)
{
    srand(12345);
    fill_input();
    generate_ref_output();

    EXPECT_EQ(qhl_hermitian_matmul_acf(H_mtx, B_mtx, C_mtx, M, K, N), 0);

    for (uint32_t i = 0; i < M * N; ++i) {
        float denom_re = std::fabs(cf_real(ref_output[i])) > 1.0f ? std::fabs(cf_real(ref_output[i])) : 1.0f;
        float denom_im = std::fabs(cf_imag(ref_output[i])) > 1.0f ? std::fabs(cf_imag(ref_output[i])) : 1.0f;
        EXPECT_LT(std::fabs(cf_real(C_mtx[i]) - cf_real(ref_output[i])) / denom_re, TOLERANCE)
            << "Real mismatch at index " << i;
        EXPECT_LT(std::fabs(cf_imag(C_mtx[i]) - cf_imag(ref_output[i])) / denom_im, TOLERANCE)
            << "Imag mismatch at index " << i;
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
    std::cout << "No scalar kernel supported for qhl_hermitian_matmul_acf\n";
    return 0;
#endif
}

