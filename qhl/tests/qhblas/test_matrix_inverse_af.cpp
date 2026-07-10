/**=============================================================================
@file
    test_matrix_inverse_af.c

@brief
    Accuracy test for qhblas_matrix_inverse_af (scalar) function

Copyright (c) 2019 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>


#ifdef __cplusplus
extern "C" {
#endif
#include "qhmath.h"
#if RUN_ON_HVX != 1
#include "qhblas.h"
#else
#define float_a8_t __attribute__ ((__aligned__(8))) float
#endif

static int32_t qhl_matrix_inverse_af(float_a8_t *input_matrix, float_a8_t *output_matrix,
                                      uint32_t dimension) {
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhblas_matrix_inverse_af(input_matrix,output_matrix,dimension);
#endif
}

#define MATRIX_N  3
#define TOLERANCE 0.0001f
#define ITERATIONS 1000

static const size_t MATRIX_ELEMS = MATRIX_N * MATRIX_N;

static const float ranges[][2] = {
    { -1000.0f, -100.0f },
    {  -100.0f,   -1.0f },
    {    -1.0f,    1.0f },
    {     1.0f,  100.0f },
    {   100.0f, 1000.0f }
};

static float mat[MATRIX_N * MATRIX_N];
static float out[MATRIX_N * MATRIX_N];
static float product[MATRIX_N * MATRIX_N];
static float singular[MATRIX_N * MATRIX_N];

static void fill_random_input(float *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    const size_t seg_len = (len / num_ranges) ? (len / num_ranges) : 1;
    for (size_t i = 0; i < len; ++i) {
        size_t seg = i / seg_len;
        if (seg >= num_ranges) seg = num_ranges - 1;
        float lo = ranges[seg][0];
        float hi = ranges[seg][1];
        arr[i] = lo + (hi - lo) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
    }
}

static void generate_ref_output(const float *A, const float *B, float *C, int32_t n)
{
    for (int32_t r = 0; r < n; ++r)
        for (int32_t c = 0; c < n; ++c) {
            float sum = 0.0f;
            for (int32_t k = 0; k < n; ++k)
                sum += A[r * n + k] * B[k * n + c];
            C[r * n + c] = sum;
        }
}

TEST(MatrixInverseAfTest, InvalidInputs)
{
    std::srand(12345);
    fill_random_input(mat, MATRIX_ELEMS);

    EXPECT_EQ(qhl_matrix_inverse_af(nullptr, out,     MATRIX_N), -1);
    EXPECT_EQ(qhl_matrix_inverse_af(mat,     nullptr, MATRIX_N), -1);
    EXPECT_EQ(qhl_matrix_inverse_af(mat,     out,     0),        -1);
    EXPECT_EQ(qhl_matrix_inverse_af(nullptr, nullptr, 0),        -1);

    std::fill(singular, singular + MATRIX_ELEMS, 1.0f);
    EXPECT_EQ(qhl_matrix_inverse_af(singular, out, MATRIX_N), -1);
}

TEST(MatrixInverseAfTest, ValidInputs)
{
    int valid_count = 0;
    std::srand(12345);

    for (int i = 0; i < ITERATIONS; ++i) {
        fill_random_input(mat, MATRIX_ELEMS);

        if (qhl_matrix_inverse_af(mat, out, MATRIX_N) == 0) {
            generate_ref_output(mat, out, product, MATRIX_N);
            for (int32_t r = 0; r < MATRIX_N; ++r)
                for (int32_t c = 0; c < MATRIX_N; ++c) {
                    float expected = (r == c) ? 1.0f : 0.0f;
                    EXPECT_NEAR(product[r * MATRIX_N + c], expected, TOLERANCE)
                        << "Element (" << r << "," << c << ") at iteration " << i;
                }
            ++valid_count;
        }
    }
    EXPECT_GT(valid_count, 0) << "No non-singular matrices generated.";
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    std::cout << "No HVX kernel supported for qhl_matrix_inverse_af\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}
#ifdef __cplusplus
}
#endif
