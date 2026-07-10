/**=============================================================================
@file
    test_matrix_inverse4x4_acf.c

@brief
    Accuracy test for __qhblas_matrix_inverse4x4_acf (scalar) function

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

static int32_t qhl_matrix_inverse4x4_acf(complex float *input_matrix,
                                          complex float*output_matrix) {
#if (RUN_ON_HVX != 1)
    return __qhblas_matrix_inverse4x4_acf(input_matrix,output_matrix);
#else
    return 0;
#endif
}

#undef MATRIX_N
#define MATRIX_N    4
#define ITERATIONS  100
#define TOLERANCE   0.0001f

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

TEST(MatrixInverse4x4AcfTest, InvalidInputs)
{
    for (size_t i = 0; i < MATRIX_ELEMS; ++i)
        singular[i] = 1.0f + 0.0f * I;
    EXPECT_EQ(qhl_matrix_inverse4x4_acf(singular, out), -1);
}

TEST(MatrixInverse4x4AcfTest, ValidInputs)
{
    memset(mat, 0, sizeof(mat));
    mat[0]  = 2.0f + 1.0f * I;
    mat[5]  = 4.0f + 2.0f * I;
    mat[10] = 5.0f + 1.0f * I;
    mat[15] = 10.0f + 3.0f * I;

    memset(ref, 0, sizeof(ref));
    ref[0]  = 1.0f / mat[0];
    ref[5]  = 1.0f / mat[5];
    ref[10] = 1.0f / mat[10];
    ref[15] = 1.0f / mat[15];

    EXPECT_EQ(qhl_matrix_inverse4x4_acf(mat, out), 0);
    for (size_t j = 0; j < MATRIX_ELEMS; ++j) {
        EXPECT_NEAR(cf_real(out[j]), cf_real(ref[j]), TOLERANCE) << "Real element " << j;
        EXPECT_NEAR(cf_imag(out[j]), cf_imag(ref[j]), TOLERANCE) << "Imag element " << j;
    }

    std::srand(12345);
    int valid_count = 0;
    for (int i = 0; i < ITERATIONS; ++i) {
        fill_random_input(mat, MATRIX_ELEMS);
        int ret = qhl_matrix_inverse4x4_acf(mat, out);
        EXPECT_TRUE(ret == 0 || ret == -1);
        if (ret == 0) ++valid_count;
    }
    EXPECT_GT(valid_count, 0);
}


int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    std::cout << "No HVX kernel supported for qhl_matrix_inverse4x4_acf\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}
#ifdef __cplusplus
}
#endif
