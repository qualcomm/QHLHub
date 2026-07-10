/**=============================================================================
@file
    test_matrix_inverse2x2_acf.c

@brief
    Accuracy test for __qhblas_matrix_inverse2x2_acf (scalar) function

Copyright (c) 2019 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <complex.h>
#ifdef __cplusplus
extern "C" {
#endif
#include "qhmath.h"
#if (RUN_ON_HVX != 1)
#include "qhblas.h"
#include "qhblas_internal.h"
#else
#include "qhcomplex.h"
#endif // RUN_ON_HVX != 1

static int32_t qhl_matrix_inverse2x2_acf(complex float *input_matrix,
                                          complex float *output_matrix) {
#if (RUN_ON_HVX != 1)
    return __qhblas_matrix_inverse2x2_acf(input_matrix,output_matrix);
#else
    return 0;
#endif
}

#undef MATRIX_N
#define MATRIX_N    2
#define ITERATIONS  1000
#define TOLERANCE   1e-5f

static const size_t MATRIX_ELEMS = MATRIX_N * MATRIX_N;

static const float ranges[][2] = {
    { -1000.0f, -100.0f },
    {  -100.0f,   -1.0f },
    {    -1.0f,    1.0f },
    {     1.0f,  100.0f },
    {   100.0f, 1000.0f }
};

static float _Complex mat[MATRIX_N * MATRIX_N];
static float _Complex out[MATRIX_N * MATRIX_N];
static float _Complex ref[MATRIX_N * MATRIX_N];
static float _Complex singular[MATRIX_N * MATRIX_N];

static inline float cf_real(float _Complex z) { return __real__ z; }
static inline float cf_imag(float _Complex z) { return __imag__ z; }

static void fill_random_input(float _Complex *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    const size_t seg_len = (len / num_ranges) ? (len / num_ranges) : 1;
    for (size_t i = 0; i < len; ++i) {
        size_t seg = i / seg_len;
        if (seg >= num_ranges) seg = num_ranges - 1;
        float lo = ranges[seg][0];
        float hi = ranges[seg][1];
        float re = lo + (hi - lo) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
        float im = lo + (hi - lo) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
        arr[i] = re + im * I;
    }
}

static bool generate_ref_output(const float _Complex *m, float _Complex *r)
{
    float _Complex det = m[0] * m[3] - m[1] * m[2];
    if (cf_real(det) == 0.0f && cf_imag(det) == 0.0f) return false;
    float _Complex inv_det = 1.0f / det;
    r[0] =  m[3] * inv_det;
    r[1] = -m[1] * inv_det;
    r[2] = -m[2] * inv_det;
    r[3] =  m[0] * inv_det;
    return true;
}

TEST(MatrixInverse2x2AcfTest, InvalidInputs)
{
    for (size_t i = 0; i < MATRIX_ELEMS; ++i)
        singular[i] = 1.0f + 0.0f * I;
    EXPECT_EQ(qhl_matrix_inverse2x2_acf(singular, out), -1);
}

TEST(MatrixInverse2x2AcfTest, ValidInputs)
{
    int valid_count = 0;
    std::srand(12345);
    for (int i = 0; i < ITERATIONS; ++i) {
        fill_random_input(mat, MATRIX_ELEMS);
        if (qhl_matrix_inverse2x2_acf(mat, out) == 0) {
            if (generate_ref_output(mat, ref)) {
                for (size_t j = 0; j < MATRIX_ELEMS; ++j) {
                    EXPECT_NEAR(cf_real(out[j]), cf_real(ref[j]), TOLERANCE) << "Real " << j;
                    EXPECT_NEAR(cf_imag(out[j]), cf_imag(ref[j]), TOLERANCE) << "Imag " << j;
                }
                ++valid_count;
            }
        }
    }
    EXPECT_GT(valid_count, 0);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    std::cout << "No HVX kernel supported for qhl_matrix_inverse2x2_acf\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}
#ifdef __cplusplus
}
#endif
