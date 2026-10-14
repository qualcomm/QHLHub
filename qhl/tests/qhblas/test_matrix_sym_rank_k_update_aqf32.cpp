/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_sym_rank_k_update_aqf32.c

@brief
    Accuracy test for qhblas_hvx_matrix_sym_rank_k_update_aqf32 (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#include "qhmath_hvx.h"
#else
typedef uint32_t qf32_t;
#endif

static int32_t qhl_aqf32_convert_asf(float *x, qf32_t *qy, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_aqf32_convert_asf(x, qy, n);
#else
    return 0;
#endif
}

static int32_t qhl_asf_convert_aqf32(qf32_t *x, float *qy, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_asf_convert_aqf32(x, qy, n);
#else
    return 0;
#endif
}

static int32_t qhl_matrix_sym_rank_k_update_aqf32(qf32_t *restrict input_matrix1,
                                                    qf32_t *restrict input_matrix2,
                                                    qf32_t *restrict output,
                                                    uint32_t n, uint32_t m) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_sym_rank_k_update_aqf32(input_matrix1, input_matrix2, output, n, m);
#else
    return 0;
#endif
}

#define MAX_N     200
#define MAX_M     256
#define TOLERANCE 0.001f

static const float ranges[][2] = {
    { -1.0f,   -1.0f   },
    { -0.001f, -0.0f     },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static float   in_mtx1_f[MAX_N * MAX_N]    __attribute__((aligned(128)));
static float   in_mtx2_f[MAX_N * MAX_M]    __attribute__((aligned(128)));
static float   out_f[MAX_N * MAX_N]        __attribute__((aligned(128)));
static float   ref_out[MAX_N * MAX_N]      __attribute__((aligned(128)));
static qf32_t  in_mtx1_qf32[MAX_N * MAX_N] __attribute__((aligned(128)));
static qf32_t  in_mtx2_qf32[MAX_N * MAX_M] __attribute__((aligned(128)));
static qf32_t  out_qf32[MAX_N * MAX_N]     __attribute__((aligned(128)));

static void fill_random_float(float *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        arr[i] = static_cast<float>(lo + (static_cast<double>(rand()) /
                                          static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

static void generate_ref_output(uint32_t n, uint32_t m)
{
    for (uint32_t i = 0; i < n; ++i)
        for (uint32_t j = 0; j < n; ++j) {
            float s = 0.0f;
            for (uint32_t k = 0; k < m; ++k)
                s += in_mtx2_f[i * m + k] * in_mtx2_f[j * m + k];
            ref_out[i * n + j] = in_mtx1_f[i * n + j] - s;
        }
}

static void prepare_inputs(uint32_t n, uint32_t m)
{
    fill_random_float(in_mtx1_f, n * n);
    fill_random_float(in_mtx2_f, n * m);
    for (uint32_t i = 0; i < n; ++i)
        for (uint32_t j = i; j < n; ++j)
            in_mtx1_f[i * n + j] = in_mtx1_f[j * n + i];
    qhl_aqf32_convert_asf(in_mtx1_f, in_mtx1_qf32, n * n);
    qhl_aqf32_convert_asf(in_mtx2_f, in_mtx2_qf32, n * m);
}

TEST(MatrixSymRankKUpdateAqf32Test, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_aqf32(nullptr,      in_mtx2_qf32, out_qf32,    MAX_N, MAX_M), -1);
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_aqf32(in_mtx1_qf32, nullptr,      out_qf32,    MAX_N, MAX_M), -1);
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_aqf32(in_mtx1_qf32, in_mtx2_qf32, nullptr,     MAX_N, MAX_M), -1);
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_aqf32(nullptr,      nullptr,      out_qf32,    MAX_N, MAX_M), -1);
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_aqf32(nullptr,      in_mtx2_qf32, nullptr,     MAX_N, MAX_M), -1);
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_aqf32(in_mtx1_qf32, nullptr,      nullptr,     MAX_N, MAX_M), -1);
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_aqf32(nullptr,      nullptr,      nullptr,     MAX_N, MAX_M), -1);
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_aqf32(in_mtx1_qf32, in_mtx2_qf32, out_qf32,   0,     MAX_M), -1);
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_aqf32(nullptr,      nullptr,      nullptr,     0,     MAX_M), -1);
    EXPECT_EQ(qhl_matrix_sym_rank_k_update_aqf32(nullptr,      nullptr,      nullptr,     0,     0    ), -1);
}

TEST(MatrixSymRankKUpdateAqf32Test, ValidInputs)
{
    const struct { uint32_t n; uint32_t m; } cases[] = {
        {  50,  64 }, {  50,  50 }, { 100, 128 }, { 100, 100 }, { 200, 256 }
    };
    const size_t num_cases = sizeof(cases) / sizeof(cases[0]);
    srand(12345);

    for (size_t c = 0; c < num_cases; ++c) {
        const uint32_t n = cases[c].n, m = cases[c].m;
        prepare_inputs(n, m);
        generate_ref_output(n, m);
        memset(out_qf32, 0, sizeof(qf32_t) * n * n);

        ASSERT_EQ(qhl_matrix_sym_rank_k_update_aqf32(in_mtx1_qf32, in_mtx2_qf32, out_qf32, n, m), 0)
            << "n=" << n << " m=" << m;

        qhl_asf_convert_aqf32(out_qf32, out_f, n * n);

        for (uint32_t i = 0; i < n * n; ++i)
            EXPECT_LE(fabsf(out_f[i] - ref_out[i]), TOLERANCE)
                << "Mismatch at " << i << " n=" << n << " m=" << m;
    }
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_matrix_sym_rank_k_update_aqf32\n";
    return 0;
#endif
}
