/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_transpose_aqf32.c

@brief
    Accuracy test for qhblas_hvx_matrix_transpose_aqf32 (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#include "qhmath_hvx.h"
#else
typedef uint32_t qf32_t;
#endif

static int32_t qhl_matrix_transpose_aqf32(qf32_t *restrict input_matrix,
                                           qf32_t *restrict output_matrix,
                                           uint32_t m, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_transpose_aqf32(input_matrix, output_matrix, m, n);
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

static int32_t qhl_asf_convert_aqf32(qf32_t *x, float *qy, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_asf_convert_aqf32(x, qy, n);
#else
    return 0;
#endif
}

#define MAX_M     33
#define MAX_N     128
#define TOLERANCE 0.5f

static float  h_input[MAX_M * MAX_N]      __attribute__((aligned(128)));
static float  h_output[MAX_N * MAX_M]     __attribute__((aligned(128)));
static float  h_ref[MAX_N * MAX_M]        __attribute__((aligned(128)));
static qf32_t q_input[MAX_M * MAX_N]      __attribute__((aligned(128)));
static qf32_t q_output[MAX_N * MAX_M]     __attribute__((aligned(128)));

static void create_input(float *data, uint32_t m, uint32_t n)
{
    for (uint32_t i = 0; i < m; ++i)
        for (uint32_t j = 0; j < n; ++j)
            data[i * n + j] = static_cast<float>(j);
}

static void create_ref_output(const float *in, float *out, uint32_t m, uint32_t n)
{
    for (uint32_t i = 0; i < m; ++i)
        for (uint32_t j = 0; j < n; ++j)
            out[j * m + i] = in[i * n + j];
}

TEST(MatrixTransposeAqf32Test, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_transpose_aqf32(q_input,  q_output,  0,    MAX_N), -1);
    EXPECT_EQ(qhl_matrix_transpose_aqf32(q_input,  q_output,  MAX_M, 0   ), -1);
    EXPECT_EQ(qhl_matrix_transpose_aqf32(q_input,  nullptr,   MAX_M, MAX_N), -1);
    EXPECT_EQ(qhl_matrix_transpose_aqf32(nullptr,  q_output,  MAX_M, MAX_N), -1);
    EXPECT_EQ(qhl_matrix_transpose_aqf32(nullptr,  nullptr,   0,    0    ), -1);
}

TEST(MatrixTransposeAqf32Test, ValidInputs)
{
    const uint32_t marray[] = {1, 31, 32, 33};
    const uint32_t narray[] = {1, 15, 32, 128};
    const size_t   nm = sizeof(marray) / sizeof(marray[0]);
    const size_t   nn = sizeof(narray) / sizeof(narray[0]);

    for (size_t qi = 0; qi < nm; ++qi) {
        for (size_t pi = 0; pi < nn; ++pi) {
            const uint32_t m = marray[qi];
            const uint32_t n = narray[pi];

            create_input(h_input, m, n);
            create_ref_output(h_input, h_ref, m, n);

            qhl_aqf32_convert_asf(h_input, q_input, m * n);
            memset(q_output, 0, sizeof(qf32_t) * n * m);

            EXPECT_EQ(qhl_matrix_transpose_aqf32(q_input, q_output, m, n), 0)
                << "m=" << m << " n=" << n;

            qhl_asf_convert_aqf32(q_output, h_output, n * m);

            for (uint32_t i = 0; i < n * m; ++i)
                EXPECT_LE(std::fabs(h_output[i] - h_ref[i]), TOLERANCE)
                    << "Mismatch at index " << i << " m=" << m << " n=" << n;
        }
    }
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
    std::cout << "No scalar kernel supported for qhl_matrix_transpose_aqf32\n";
    return 0;
#endif
}
