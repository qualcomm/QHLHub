/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_cholesky_decomposition_af.c

@brief
    Accuracy test for qhblas_hvx_cholesky_decomposition_af (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include "qhmath.h"

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_cholesky_decomposition_af(float *restrict input_matrix,
                                              float *restrict output, uint32_t m) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_cholesky_decomposition_af(input_matrix, output, m);
#else
    return 0;
#endif
}

#define M         300
#define TOLERANCE 0.001f

static float input_arr[M * M];
static float output_arr[M * M];
static float ref_output[M * M];

static void fill_random_input(uint32_t m)
{
    float lo = 1.0f, hi = 2.0f;
    for (uint32_t i = 0; i < m; i++) {
        for (uint32_t j = 0; j <= i; j++) {
            float v = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
            if (j == i) v *= (float)(i + m);
            input_arr[i * m + j] = v;
            input_arr[j * m + i] = v;
        }
    }
}

static float dotprod(const float *a, const float *b, int end)
{
    float s = 0.0f;
    for (int k = 0; k < end; k++)
        s += a[k] * b[k];
    return s;
}

static void generate_ref_output(uint32_t m)
{
    memset(ref_output, 0, sizeof(float) * m * m);
    for (int i = 0; i < (int)m; i++) {
        for (int j = 0; j <= i; j++) {
            float s = dotprod(&ref_output[i * m], &ref_output[j * m], j);
            if (i == j)
                ref_output[i * m + j] = (float)sqrtf(input_arr[i * m + i] - s);
            else
                ref_output[i * m + j] = (1.0f / ref_output[j * m + j]) * (input_arr[i * m + j] - s);
        }
    }
}

TEST(CholeskyDecompositionAfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_cholesky_decomposition_af(nullptr,   output_arr, M), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_af(input_arr, nullptr,    M), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_af(input_arr, output_arr, 0), -1);
}

TEST(CholeskyDecompositionAfTest, ValidInputs)
{
    srand(12345);
    fill_random_input(M);
    generate_ref_output(M);

    memset(output_arr, 0, sizeof(float) * M * M);
    EXPECT_EQ(qhl_cholesky_decomposition_af(input_arr, output_arr, M), 0);

    for (uint32_t i = 0; i < M * M; i++)
        EXPECT_LE(std::fabs(ref_output[i] - output_arr[i]), TOLERANCE)
            << "Mismatch at index " << i;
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
    std::cout << "No scalar kernel supported for qhl_cholesky_decomposition_af\n";
    return 0;
#endif
}
