/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_back_substitution_af.c

@brief
    Accuracy test for qhblas_hvx_back_substitution_af (vector) function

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

static int32_t qhl_back_substitution_af(float *restrict input_matrix1,float *restrict input_matrix2,\
                                         float *restrict output, uint32_t m) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_back_substitution_af(input_matrix1, input_matrix2, output, m);
#else
    return 0;
#endif
}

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

static float input_mtx1[M * M];
static float input_vec[M];
static float output_arr[M];
static float ref_output[M];

static void transpose(float *in, int n)
{
    for (int i = 0; i < n; i++)
        for (int j = 0; j < i; j++) {
            float tmp = in[i * n + j];
            in[i * n + j] = in[j * n + i];
            in[j * n + i] = tmp;
        }
}

static void fill_random_input(uint32_t m)
{
    float lo = 1.0f, hi = 2.0f;
    float *tmp = (float *)malloc(sizeof(float) * m * m);
    for (uint32_t i = 0; i < m; i++) {
        for (uint32_t j = 0; j <= i; j++) {
            float v = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
            if (j == i) v *= (float)(i + m);
            tmp[i * m + j] = v;
            tmp[j * m + i] = v;
        }
    }
    qhl_cholesky_decomposition_af(tmp, input_mtx1, m);
    transpose(input_mtx1, m);
    for (uint32_t i = 0; i < m; i++)
        input_vec[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    free(tmp);
}

static void generate_ref_output(uint32_t m)
{
    for (int i = (int)m - 1; i >= 0; i--) {
        float s = 0.0f;
        for (int j = i + 1; j < (int)m; j++)
            s += input_mtx1[i * m + j] * ref_output[j];
        ref_output[i] = (input_vec[i] - s) / input_mtx1[i * m + i];
    }
}

TEST(BackSubstitutionAfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_back_substitution_af(nullptr,    input_vec, output_arr, M), -1);
    EXPECT_EQ(qhl_back_substitution_af(input_mtx1, nullptr,   output_arr, M), -1);
    EXPECT_EQ(qhl_back_substitution_af(input_mtx1, input_vec, nullptr,    M), -1);
    EXPECT_EQ(qhl_back_substitution_af(input_mtx1, input_vec, output_arr, 0), -1);
}

TEST(BackSubstitutionAfTest, ValidInputs)
{
    srand(12345);
    fill_random_input(M);
    generate_ref_output(M);

    memset(output_arr, 0, sizeof(float) * M);
    EXPECT_EQ(qhl_back_substitution_af(input_mtx1, input_vec, output_arr, M), 0);

    for (uint32_t i = 0; i < M; i++)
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
    std::cout << "No scalar kernel supported for qhl_back_substitution_af\n";
    return 0;
#endif
}
