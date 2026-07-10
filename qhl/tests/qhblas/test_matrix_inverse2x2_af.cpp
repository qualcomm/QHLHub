/**=============================================================================
@file
    test_matrix_inverse2x2_af.c

@brief
    Accuracy test for __qhblas_matrix_inverse2x2_af (scalar) function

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

static int32_t qhl_matrix_inverse2x2_af(float_a8_t *input_matrix, float_a8_t *output_matrix) {
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return __qhblas_matrix_inverse2x2_af(input_matrix,output_matrix);
#endif
}

#define MATRIX_N  2
static const size_t MATRIX_ELEMS = MATRIX_N * MATRIX_N;
#define TOLERANCE 0.0001f
#define ITERATIONS 1000

static float mat[MATRIX_ELEMS];
static float out[MATRIX_ELEMS];
static float ref[MATRIX_ELEMS];
static float singular[MATRIX_ELEMS];

static const float ranges[][2] = {
    { -1000.0f, -100.0f },
    {  -100.0f,   -1.0f },
    {    -1.0f,    1.0f },
    {     1.0f,  100.0f },
    {   100.0f, 1000.0f }
};

static void fill_random_input(float *mat, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    const size_t seg_len = (len / num_ranges) ? (len / num_ranges) : 1;
    for (size_t i = 0; i < len; ++i) {
        size_t seg = i / seg_len;
        if (seg >= num_ranges) seg = num_ranges - 1;
        float lo = ranges[seg][0];
        float hi = ranges[seg][1];
        mat[i] = lo + (hi - lo) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
    }
}

static void generate_ref_output(const float *mat, float *ref)
{
    float det = mat[0] * mat[3] - mat[1] * mat[2];
    float inv_det = 1.0f / det;
    ref[0] =  mat[3] * inv_det;
    ref[1] = -mat[1] * inv_det;
    ref[2] = -mat[2] * inv_det;
    ref[3] =  mat[0] * inv_det;
}

TEST(MatrixInverse2x2AfTest, InvalidInputs)
{
    std::fill(singular, singular + MATRIX_ELEMS, 1.0f);
    EXPECT_EQ(qhl_matrix_inverse2x2_af(singular, out), -1);
}

TEST(MatrixInverse2x2AfTest, ValidInputs)
{
    const float tolerance = 1e-5f;
    int valid_count = 0;

    std::srand(12345);

    for (int i = 0; i < ITERATIONS; ++i) {
        fill_random_input(mat, MATRIX_ELEMS);

        if (qhl_matrix_inverse2x2_af(mat, out) == 0) {
            generate_ref_output(mat, ref);
            for (size_t j = 0; j < MATRIX_ELEMS; ++j) {
                EXPECT_NEAR(out[j], ref[j], tolerance) << "Element " << j << " at iteration " << i;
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
    std::cout << "No HVX kernel supported for qhl_matrix_inverse2x2_af\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}
#ifdef __cplusplus
}
#endif
