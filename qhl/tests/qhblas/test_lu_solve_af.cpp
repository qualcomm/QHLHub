/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_lu_solve_af.c

@brief
    Accuracy test for qhblas_hvx_lu_solve_af (vector) function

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

static int32_t qhl_lu_solve_af(float *restrict input_matrix, float *restrict input_vector,
                                float *restrict output_vector, float *restrict lu_scratch,
                                int32_t *restrict piv_scratch, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_lu_solve_af(input_matrix, input_vector, output_vector, lu_scratch, piv_scratch, n);
#else
    return 0;
#endif
}

#define N         64
#define TOLERANCE 1e-3f

static float input_mtx[N * N];
static float input_vec[N];
static float output_vec[N];
static float lu_scratch[N * N];
static int32_t piv_scratch[N];
static float residual[N];

static void fill_input(uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        for (uint32_t j = 0; j < n; ++j)
            input_mtx[i * n + j] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
        input_mtx[i * n + i] += 100.0f;
        input_vec[i] = (float)((i * 3) % 50) - 25.0f;
    }
}

static void compute_residual(uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i) {
        float sum = 0.0f;
        for (uint32_t j = 0; j < n; ++j)
            sum += input_mtx[i * n + j] * output_vec[j];
        residual[i] = sum - input_vec[i];
    }
}

TEST(LuSolveAfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_lu_solve_af(nullptr,    input_vec,  output_vec, lu_scratch, piv_scratch, N), -1);
    EXPECT_EQ(qhl_lu_solve_af(input_mtx,  nullptr,    output_vec, lu_scratch, piv_scratch, N), -1);
    EXPECT_EQ(qhl_lu_solve_af(input_mtx,  input_vec,  nullptr,    lu_scratch, piv_scratch, N), -1);
    EXPECT_EQ(qhl_lu_solve_af(input_mtx,  input_vec,  output_vec, nullptr,    piv_scratch, N), -1);
    EXPECT_EQ(qhl_lu_solve_af(input_mtx,  input_vec,  output_vec, lu_scratch, nullptr,     N), -1);
    EXPECT_EQ(qhl_lu_solve_af(input_mtx,  input_vec,  output_vec, lu_scratch, piv_scratch, 0), -1);
}

TEST(LuSolveAfTest, ValidInputs)
{
    srand(12345);
    fill_input(N);

    EXPECT_EQ(qhl_lu_solve_af(input_mtx, input_vec, output_vec, lu_scratch, piv_scratch, N), 0);

    compute_residual(N);
    for (uint32_t i = 0; i < N; ++i) {
        float denom = std::fabs(input_vec[i]) > 1.0f ? std::fabs(input_vec[i]) : 1.0f;
        EXPECT_LT(std::fabs(residual[i]) / denom, TOLERANCE) << "Residual mismatch at i=" << i;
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
    std::cout << "No scalar kernel supported for qhl_lu_solve_af\n";
    return 0;
#endif
}
