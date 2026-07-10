/**=============================================================================
@file
    test_matrix_inverse3x3_af.c

@brief
    Accuracy test for __qhblas_matrix_inverse3x3_af (scalar) function

Copyright (c) 2019 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cmath>

#ifdef __cplusplus
extern "C" {
#endif
#if RUN_ON_HVX != 1
#include "qhmath.h"
#include "qhblas.h"
#include "qhblas_internal.h"
#else
#define float_a8_t __attribute__ ((__aligned__(8))) float
#endif

static int32_t qhl_matrix_inverse3x3_af(float_a8_t *input_matrix, float_a8_t *output_matrix) {
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return __qhblas_matrix_inverse3x3_af(input_matrix,output_matrix);
#endif
}

#define MATRIX_N  3
#define TOLERANCE 0.0001f
#define ITERATIONS 1000

static float input_data[MATRIX_N * MATRIX_N];
static float output_data[MATRIX_N * MATRIX_N];

static const float ranges[][2] = {
    { -1000.0f, -100.0f },
    {  -100.0f,   -1.0f },
    {    -1.0f,    1.0f },
    {     1.0f,  100.0f },
    {   100.0f, 1000.0f }
};

static void fill_random_input(float *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const float lo = ranges[i % num_ranges][0];
        const float hi = ranges[i % num_ranges][1];
        arr[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }
}

TEST(MatrixInverse3x3AfTest, ValidInputs)
{
    srand(12345);
    int32_t errors = 0;

    for (int w = 0; w < ITERATIONS; ++w) {
        fill_random_input(input_data, MATRIX_N * MATRIX_N);
        int32_t ret = qhl_matrix_inverse3x3_af(input_data, output_data);
        if (ret == 0) {
            for (int i = 0; i < MATRIX_N; ++i) {
                for (int j = 0; j < MATRIX_N; ++j) {
                    float sum = 0.0f;
                    for (int k = 0; k < MATRIX_N; ++k)
                        sum += input_data[i * MATRIX_N + k] * output_data[k * MATRIX_N + j];
                    float expected = (i == j) ? 1.0f : 0.0f;
                    if (std::fabs(sum - expected) > TOLERANCE) ++errors;
                }
            }
        }
    }
    EXPECT_EQ(errors, 0) << errors << " element errors across " << ITERATIONS << " iterations";
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    std::cout << "No HVX kernel supported for qhl_matrix_inverse3x3_af\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}
#ifdef __cplusplus
}
#endif
