/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_back_substitution_aqf32.c

@brief
    Accuracy test for qhblas_hvx_back_substitution_aqf32 (vector) function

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

static int32_t qhl_asf_convert_aqf32(qf32_t *x, float *qy, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_asf_convert_aqf32(x, qy, n);
#else
    return 0;
#endif
}

static int32_t qhl_aqf32_convert_asf(float *x, qf32_t *qy, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_aqf32_convert_asf(x, qy, n);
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

static int32_t qhl_back_substitution_aqf32(qf32_t *restrict input_matrix1,
                                            qf32_t *restrict input_matrix2,
                                            qf32_t *restrict output, uint32_t m) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_back_substitution_aqf32(input_matrix1, input_matrix2, output, m);
#else
    return 0;
#endif
}

#define M         300
#define TOLERANCE 0.001f

static float   in_mtx1_f[M * M]     __attribute__((aligned(128)));
static float   in_mtx2_f[M]         __attribute__((aligned(128)));
static float   out_f[M]             __attribute__((aligned(128)));
static float   ref_out[M]           __attribute__((aligned(128)));
static qf32_t  in_mtx1_qf32[M * M]  __attribute__((aligned(128)));
static qf32_t  in_mtx2_qf32[M]      __attribute__((aligned(128)));
static qf32_t  out_qf32[M]          __attribute__((aligned(128)));

static void transpose_inplace(float *mtx, int n)
{
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < i; ++j) {
            float tmp = mtx[i * n + j];
            mtx[i * n + j] = mtx[j * n + i];
            mtx[j * n + i] = tmp;
        }
}

static void generate_input(uint32_t m)
{
    const float lo = 1.0f, hi = 2.0f;
    float *temp = static_cast<float *>(malloc(sizeof(float) * m * m));
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j <= i; ++j) {
            float v = lo + (hi - lo) *
                      (static_cast<float>(rand()) / static_cast<float>(RAND_MAX));
            temp[i * m + j] = v;
            temp[j * m + i] = v;
        }
        temp[i * m + i] += 2.0f * static_cast<float>(m);
    }
    qhl_cholesky_decomposition_af(temp, in_mtx1_f, m);
    transpose_inplace(in_mtx1_f, m);
    for (uint32_t i = 0; i < m; ++i)
        in_mtx2_f[i] = lo + (hi - lo) *
                        (static_cast<float>(rand()) / static_cast<float>(RAND_MAX));
    free(temp);
}

static void generate_ref_output(uint32_t m)
{
    for (int i = static_cast<int>(m) - 1; i >= 0; --i) {
        float s = 0.0f;
        for (int k = i + 1; k < static_cast<int>(m) - i; ++k)
            s += in_mtx1_f[i * m + k] * ref_out[k];
        ref_out[i] = (in_mtx2_f[i] - s) / in_mtx1_f[i * m + i];
    }
}

TEST(BackSubstitutionAqf32Test, InvalidInputs)
{
    EXPECT_EQ(qhl_back_substitution_aqf32(in_mtx1_qf32, in_mtx2_qf32, out_qf32,  0), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(in_mtx1_qf32, in_mtx2_qf32, nullptr,   M), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(in_mtx1_qf32, in_mtx2_qf32, nullptr,   0), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(in_mtx1_qf32, nullptr,      out_qf32,  M), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(in_mtx1_qf32, nullptr,      out_qf32,  0), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(in_mtx1_qf32, nullptr,      nullptr,   M), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(in_mtx1_qf32, nullptr,      nullptr,   0), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(nullptr,      in_mtx2_qf32, out_qf32,  M), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(nullptr,      in_mtx2_qf32, out_qf32,  0), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(nullptr,      in_mtx2_qf32, nullptr,   M), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(nullptr,      in_mtx2_qf32, nullptr,   0), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(nullptr,      nullptr,      out_qf32,  M), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(nullptr,      nullptr,      out_qf32,  0), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(nullptr,      nullptr,      nullptr,   M), -1);
    EXPECT_EQ(qhl_back_substitution_aqf32(nullptr,      nullptr,      nullptr,   0), -1);
}

TEST(BackSubstitutionAqf32Test, ValidInputs)
{
    srand(12345);
    generate_input(M);

    memset(ref_out, 0, sizeof(ref_out));
    generate_ref_output(M);

    qhl_aqf32_convert_asf(in_mtx1_f, in_mtx1_qf32, M * M);
    qhl_aqf32_convert_asf(in_mtx2_f, in_mtx2_qf32, M);
    memset(out_qf32, 0, sizeof(out_qf32));

    ASSERT_EQ(qhl_back_substitution_aqf32(in_mtx1_qf32, in_mtx2_qf32, out_qf32, M), 0);

    qhl_asf_convert_aqf32(out_qf32, out_f, M);

    for (uint32_t i = 0; i < M; ++i) {
        float err = fabsf(out_f[i] - ref_out[i]);
        EXPECT_LE(err, TOLERANCE)
            << "Mismatch at index " << i
            << ": got=" << out_f[i] << " ref=" << ref_out[i];
    }
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_back_substitution_aqf32\n";
    return 0;
#endif
}
