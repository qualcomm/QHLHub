/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_integrate_ahf.c

@brief
    Accuracy test for qhblas_hvx_matrix_integrate_ahf (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_matrix_integrate_ahf(__fp16 *input, __fp16 *output,
                                         uint32_t m, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_integrate_ahf(input, output, m, n);
#else
    return 0;
#endif
}

static __fp16 s_in[16]  __attribute__((aligned(128)));
static __fp16 s_out[16] __attribute__((aligned(128)));

static void fill_random_fp16(__fp16 *arr, uint32_t len)
{
    for (uint32_t i = 0; i < len; ++i) {
        float sign = ((rand() % 2) == 0) ? 1.0f : -1.0f;
        arr[i] = static_cast<__fp16>(sign * (static_cast<float>(rand()) /
                                             static_cast<float>(RAND_MAX)));
    }
}

static float saturate_fp16(float x)
{
    if (std::isinf(x))
        return (x > 0.0f) ? 65504.0f : -65504.0f;
    if (x >  65504.0f) return  65504.0f;
    if (x < -65504.0f) return -65504.0f;
    return x;
}

static void create_ref_output(const __fp16 *input, __fp16 *ref,
                               uint32_t m, uint32_t n)
{
    float sum = 0.0f;
    for (uint32_t j = 0; j < n; ++j) {
        sum += static_cast<float>(input[j]);
        sum = saturate_fp16(sum);
        ref[j] = static_cast<__fp16>(sum);
    }
    for (uint32_t i = 1; i < m; ++i) {
        sum = 0.0f;
        for (uint32_t j = 0; j < n; ++j) {
            sum += static_cast<float>(input[i * n + j]);
            sum = saturate_fp16(sum);
            float temp = sum + static_cast<float>(ref[(i - 1) * n + j]);
            temp = saturate_fp16(temp);
            ref[i * n + j] = static_cast<__fp16>(temp);
        }
    }
}

TEST(MatrixIntegrateAhfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_integrate_ahf(s_in,    s_out,   0, 4),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(s_in,    s_out,   4, 0),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(s_in,    s_out,   0, 0),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(s_in,    nullptr, 4, 4),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(s_in,    nullptr, 0, 4),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(s_in,    nullptr, 4, 0),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(s_in,    nullptr, 0, 0),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(nullptr, s_out,   4, 4),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(nullptr, s_out,   0, 4),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(nullptr, s_out,   4, 0),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(nullptr, s_out,   0, 0),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(nullptr, nullptr, 4, 4),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(nullptr, nullptr, 0, 4),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(nullptr, nullptr, 4, 0),   -1);
    EXPECT_EQ(qhl_matrix_integrate_ahf(nullptr, nullptr, 0, 0),   -1);
}

TEST(MatrixIntegrateAhfTest, ValidInputs)
{
    const uint32_t m = 512;
    const uint32_t n = 512;
    const uint32_t total = m * n;
    const float    epsilon = 5000.0f;

    srand(12345);

    __fp16 *input  = static_cast<__fp16 *>(malloc(total * sizeof(__fp16)));
    __fp16 *output = static_cast<__fp16 *>(malloc(total * sizeof(__fp16)));
    __fp16 *ref    = static_cast<__fp16 *>(malloc(total * sizeof(__fp16)));

    ASSERT_NE(input,  nullptr);
    ASSERT_NE(output, nullptr);
    ASSERT_NE(ref,    nullptr);

    fill_random_fp16(input, total);
    create_ref_output(input, ref, m, n);

    ASSERT_EQ(qhl_matrix_integrate_ahf(input, output, m, n), 0);

    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            float diff = fabsf(static_cast<float>(output[i * n + j]) -
                               static_cast<float>(ref[i * n + j]));
            EXPECT_LE(diff, epsilon)
                << "Mismatch at [" << i << "," << j << "]";
        }
    }

    free(input); free(output); free(ref);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
  #if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79
    return RUN_ALL_TESTS();
  #else
    std::cout << "HVX float not supported for this architecture\n";
    return 0;
  #endif
#else
    std::cout << "No scalar kernel supported for qhl_matrix_integrate_ahf\n";
    return 0;
#endif
}
