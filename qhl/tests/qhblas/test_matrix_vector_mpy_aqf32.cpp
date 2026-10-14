/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_matrix_vector_mpy_aqf32.c

@brief
    Accuracy test for qhblas_hvx_matrix_vector_mpy_aqf32 (vector) function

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

static int32_t qhl_matrix_vector_mpy_aqf32(qf32_t *input_matrix, qf32_t *input_vector,
                                             qf32_t *output, uint32_t m, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_matrix_vector_mpy_aqf32(input_matrix, input_vector, output, m, n);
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

#define MAT_M     100
#define MAT_N     100
#define TOLERANCE 0.1f

static const float ranges[][2] = {
    { -1.0f,   -1.0f   },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static float  h_matrix[MAT_N * MAT_M]  __attribute__((aligned(128)));
static float  h_vector[MAT_M]          __attribute__((aligned(128)));
static float  h_output[MAT_N]          __attribute__((aligned(128)));
static float  h_ref[MAT_N]             __attribute__((aligned(128)));
static qf32_t q_matrix[MAT_N * MAT_M]  __attribute__((aligned(128)));
static qf32_t q_vector[MAT_M]          __attribute__((aligned(128)));
static qf32_t q_output[MAT_N]          __attribute__((aligned(128)));

static void fill_random_input(float *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const float lo = ranges[i % num_ranges][0];
        const float hi = ranges[i % num_ranges][1];
        arr[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }
}

static void generate_ref_output(uint32_t m)
{
    memset(h_ref, 0, sizeof(float) * MAT_N);
    for (uint32_t i = 0; i < MAT_N; ++i)
        for (uint32_t j = 0; j < m; ++j)
            h_ref[i] += h_matrix[i * m + j] * h_vector[j];
}

TEST(MatrixVectorMpyAqf32Test, InvalidInputs)
{
    EXPECT_EQ(qhl_matrix_vector_mpy_aqf32(nullptr,   q_vector, q_output, MAT_M, MAT_N), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_aqf32(q_matrix,  nullptr,  q_output, MAT_M, MAT_N), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_aqf32(q_matrix,  q_vector, nullptr,  MAT_M, MAT_N), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_aqf32(q_matrix,  q_vector, q_output, 0,     MAT_N), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_aqf32(q_matrix,  q_vector, q_output, MAT_M, 0    ), -1);
    EXPECT_EQ(qhl_matrix_vector_mpy_aqf32(nullptr,   nullptr,  nullptr,  0,     0    ), -1);
}

TEST(MatrixVectorMpyAqf32Test, ValidInputs)
{
    srand(12345);
    fill_random_input(h_matrix, MAT_N * MAT_M);
    fill_random_input(h_vector, MAT_M);
    generate_ref_output(MAT_M);

    qhl_aqf32_convert_asf(h_matrix, q_matrix, MAT_N * MAT_M);
    qhl_aqf32_convert_asf(h_vector, q_vector, MAT_M);
    memset(q_output, 0, sizeof(qf32_t) * MAT_N);

    EXPECT_EQ(qhl_matrix_vector_mpy_aqf32(q_matrix, q_vector, q_output, MAT_M, MAT_N), 0);

    qhl_asf_convert_aqf32(q_output, h_output, MAT_N);

    for (uint32_t i = 0; i < MAT_N; ++i)
        EXPECT_LE(std::fabs(h_ref[i] - h_output[i]), TOLERANCE)
            << "Mismatch at row " << i;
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
    std::cout << "No scalar kernel supported for qhl_matrix_vector_mpy_aqf32\n";
    return 0;
#endif
}
