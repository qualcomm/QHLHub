/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_hermitian_transpose_acf.c

@brief
    Accuracy test for qhblas_hvx_hermitian_transpose_acf (vector) function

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

static int32_t qhl_hermitian_transpose_acf(float complex *restrict input, float complex *restrict output,
                                            uint32_t m, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_hermitian_transpose_acf(input, output, m, n);
#else
    return 0;
#endif
}

#define M         18
#define N         20
#define TOLERANCE 1e-5f

static float complex input_mtx[M * N];
static float complex output_mtx[N * M];
static float complex ref_output[N * M];

static inline float cf_real(float complex z) { return __real__ z; }
static inline float cf_imag(float complex z) { return __imag__ z; }

static void fill_input()
{
    for (uint32_t i = 0; i < M * N; ++i) {
        float re = -10.0f + 20.0f * ((float)rand() / (float)RAND_MAX);
        float im = -10.0f + 20.0f * ((float)rand() / (float)RAND_MAX);
        input_mtx[i] = re + im * I;
    }
}

static void generate_ref_output()
{
    for (uint32_t i = 0; i < M; ++i) {
        for (uint32_t j = 0; j < N; ++j) {
            float re = __real__ input_mtx[i * N + j];
            float im = __imag__ input_mtx[i * N + j];

            ref_output[j * M + i] = re - im * I;
        }
    }
}
TEST(HermitianTransposeAcfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_hermitian_transpose_acf(nullptr,    output_mtx, M, N), -1);
    EXPECT_EQ(qhl_hermitian_transpose_acf(input_mtx,  nullptr,    M, N), -1);
    EXPECT_EQ(qhl_hermitian_transpose_acf(input_mtx,  output_mtx, 0, N), -1);
    EXPECT_EQ(qhl_hermitian_transpose_acf(input_mtx,  output_mtx, M, 0), -1);
}

TEST(HermitianTransposeAcfTest, ValidInputs)
{
    srand(12345);
    fill_input();
    generate_ref_output();

    EXPECT_EQ(qhl_hermitian_transpose_acf(input_mtx, output_mtx, M, N), 0);

    for (uint32_t i = 0; i < N * M; ++i) {
        float denom_re = std::fabs(cf_real(ref_output[i])) > 1.0f ? std::fabs(cf_real(ref_output[i])) : 1.0f;
        float denom_im = std::fabs(cf_imag(ref_output[i])) > 1.0f ? std::fabs(cf_imag(ref_output[i])) : 1.0f;
        EXPECT_LT(std::fabs(cf_real(output_mtx[i]) - cf_real(ref_output[i])) / denom_re, TOLERANCE)
            << "Real mismatch at index " << i;
        EXPECT_LT(std::fabs(cf_imag(output_mtx[i]) - cf_imag(ref_output[i])) / denom_im, TOLERANCE)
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
    std::cout << "No scalar kernel supported for qhl_hermitian_transpose_acf\n";
    return 0;
#endif
}
