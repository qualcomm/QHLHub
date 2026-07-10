/**=============================================================================
@file
    test_matrix_inverse_acf.c

@brief
    Accuracy test for qhblas_matrix_inverse_acf (scalar) function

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
#if RUN_ON_HVX != 1
#include "qhblas.h"
#else
#include "qhcomplex.h"
#endif // RUN_ON_HVX != 1

static int32_t qhl_matrix_inverse_acf(complex float *input_matrix,
                                       complex float *output_matrix,
                                       uint32_t dimension) {
#if (RUN_ON_HVX != 1)
    return qhblas_matrix_inverse_acf(input_matrix,output_matrix,dimension);
#else
    return 0;
#endif
}

#define MATRIX_N    3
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
static float _Complex product[MATRIX_N * MATRIX_N];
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

static void generate_ref_output(const float _Complex *A, const float _Complex *B,
                                 float _Complex *C, int32_t n)
{
    for (int32_t r = 0; r < n; ++r)
        for (int32_t c = 0; c < n; ++c) {
            float _Complex sum = 0.0f + 0.0f * I;
            for (int32_t k = 0; k < n; ++k)
                sum += A[r * n + k] * B[k * n + c];
            C[r * n + c] = sum;
        }
}

TEST(MatrixInverseAcfTest, InvalidInputs)
{
    std::srand(12345);
    fill_random_input(mat, MATRIX_ELEMS);

    EXPECT_EQ(qhl_matrix_inverse_acf(nullptr, out,     MATRIX_N), -1);
    EXPECT_EQ(qhl_matrix_inverse_acf(mat,     nullptr, MATRIX_N), -1);
    EXPECT_EQ(qhl_matrix_inverse_acf(mat,     out,     0),        -1);
    EXPECT_EQ(qhl_matrix_inverse_acf(nullptr, nullptr, 0),        -1);

    for (size_t i = 0; i < MATRIX_ELEMS; ++i)
        singular[i] = 1.0f + 0.0f * I;
    EXPECT_EQ(qhl_matrix_inverse_acf(singular, out, MATRIX_N), -1);
}

TEST(MatrixInverseAcfTest, ValidInputs)
{
    int valid_count = 0;
    std::srand(12345);
    for (int i = 0; i < ITERATIONS; ++i) {
        fill_random_input(mat, MATRIX_ELEMS);
        if (qhl_matrix_inverse_acf(mat, out, MATRIX_N) == 0) {
            generate_ref_output(mat, out, product, MATRIX_N);
            for (int32_t r = 0; r < MATRIX_N; ++r)
                for (int32_t c = 0; c < MATRIX_N; ++c) {
                    float expected = (r == c) ? 1.0f : 0.0f;
                    EXPECT_NEAR(cf_real(product[r * MATRIX_N + c]), expected, TOLERANCE)
                        << "Real (" << r << "," << c << ")";
                    EXPECT_NEAR(cf_imag(product[r * MATRIX_N + c]), 0.0f, TOLERANCE)
                        << "Imag (" << r << "," << c << ")";
                }
            ++valid_count;
        }
    }
    EXPECT_GT(valid_count, 0);
}


int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    std::cout << "No HVX kernel supported for qhl_matrix_inverse_acf\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}
#ifdef __cplusplus
}
#endif
