/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_forward_substitution_af.c

@brief
    Accuracy test for qhblas_hvx_forward_substitution_af (vector) function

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

static int32_t qhl_forward_substitution_af(float *restrict input_matrix1,
                                            float *restrict input_matrix2,
                                            float *restrict output, uint32_t m) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_forward_substitution_af(input_matrix1, input_matrix2, output, m);
#else
    return 0;
#endif
}

#define M         300
#define TOLERANCE 0.001f

static float in_mtx1[M * M];
static float in_mtx2[M];
static float out_arr[M];
static float ref_out[M];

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
    qhl_cholesky_decomposition_af(tmp, in_mtx1, m);
    for (uint32_t i = 0; i < m; i++)
        in_mtx2[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    free(tmp);
}

static void generate_ref_output(uint32_t m)
{
    for (uint32_t i = 0; i < m; i++) {
        float s = 0.0f;
        for (uint32_t j = 0; j < i; j++)
            s += in_mtx1[i * m + j] * ref_out[j];
        ref_out[i] = (in_mtx2[i] - s) / in_mtx1[i * m + i];
    }
}

TEST(ForwardSubstitutionAfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_forward_substitution_af(nullptr,  in_mtx2, out_arr, M), -1);
    EXPECT_EQ(qhl_forward_substitution_af(in_mtx1,  nullptr, out_arr, M), -1);
    EXPECT_EQ(qhl_forward_substitution_af(in_mtx1,  in_mtx2, nullptr, M), -1);
    EXPECT_EQ(qhl_forward_substitution_af(in_mtx1,  in_mtx2, out_arr, 0), -1);
}

TEST(ForwardSubstitutionAfTest, ValidInputs)
{
    srand(12345);
    fill_random_input(M);
    memset(ref_out, 0, sizeof(ref_out));
    generate_ref_output(M);
    memset(out_arr, 0, sizeof(out_arr));

    EXPECT_EQ(qhl_forward_substitution_af(in_mtx1, in_mtx2, out_arr, M), 0);

    for (uint32_t i = 0; i < M; i++)
        EXPECT_LE(std::fabs(ref_out[i] - out_arr[i]), TOLERANCE)
            << "Mismatch at index " << i;
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_forward_substitution_af\n";
    return 0;
#endif
}
