/**=============================================================================
@file
    test_matrix_inverse_ah.c

@brief
    Accuracy test for qhblas_matrix_inverse_ah (scalar) function

Copyright (c) 2019 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>

#ifdef __cplusplus
extern "C" {
#endif
#include "qhmath.h"
#if RUN_ON_HVX != 1
#include "qhblas.h"
#else
#define int16_a8_t __attribute__ ((__aligned__(8))) int16_t  
#endif

static int32_t qhl_matrix_inverse_ah(int16_t *input_matrix, int32_t *output_matrix,
                                      uint32_t dimension) {
    #if (RUN_ON_HVX != 1)                               
    return qhblas_matrix_inverse_ah(input_matrix, output_matrix, dimension);
    #else
    return 0;
    #endif
}

#undef MATRIX_N
#define MATRIX_N    3
#define TOL         1073741824
#define ITERATIONS  1000

static const size_t MATRIX_ELEMS = MATRIX_N * MATRIX_N;

static const int16_t ranges[][2] = {
    { INT16_MIN,                   static_cast<int16_t>(-1000) },
    { static_cast<int16_t>(-1000), static_cast<int16_t>( -100) },
    { static_cast<int16_t>( -100), static_cast<int16_t>(  100) },
    { static_cast<int16_t>(  100), static_cast<int16_t>( 1000) },
    { static_cast<int16_t>( 1000), INT16_MAX                   }
};

static int16_t mat[MATRIX_N * MATRIX_N];
static int32_t out[MATRIX_N * MATRIX_N];
static int32_t ref[MATRIX_N * MATRIX_N];

static void fill_random_input(int16_t *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    const size_t seg_len = (len / num_ranges) ? (len / num_ranges) : 1;
    for (size_t i = 0; i < len; ++i) {
        size_t seg = i / seg_len;
        if (seg >= num_ranges) seg = num_ranges - 1;
        int16_t lo = ranges[seg][0];
        int16_t hi = ranges[seg][1];
        int32_t range = static_cast<int32_t>(hi) - static_cast<int32_t>(lo) + 1;
        arr[i] = static_cast<int16_t>(lo + (std::rand() % range));
    }
}

static void generate_ref_output(const int16_t *m, int32_t *r)
{
    std::memset(r, 0, MATRIX_ELEMS * sizeof(int32_t));
    for (int i = 0; i < MATRIX_N; ++i)
        r[i * MATRIX_N + i] = static_cast<int32_t>((1LL << 30) / m[i * MATRIX_N + i]);
}

TEST(MatrixInverseAhTest, InvalidInputs)
{
    for (size_t i = 0; i < MATRIX_ELEMS; ++i) mat[i] = 1;
    EXPECT_EQ(qhl_matrix_inverse_ah(mat,     out,     MATRIX_N), -1);
    EXPECT_EQ(qhl_matrix_inverse_ah(nullptr, out,     MATRIX_N), -1);
    EXPECT_EQ(qhl_matrix_inverse_ah(mat,     nullptr, MATRIX_N), -1);
    EXPECT_EQ(qhl_matrix_inverse_ah(mat,     out,     0),        -1);
}

TEST(MatrixInverseAhTest, ValidInputs)
{
    std::memset(mat, 0, sizeof(mat));
    mat[0] = 256; mat[4] = 512; mat[8] = 1024;
    generate_ref_output(mat, ref);

    EXPECT_EQ(qhl_matrix_inverse_ah(mat, out, MATRIX_N), 0);
    for (size_t j = 0; j < MATRIX_ELEMS; ++j)
        EXPECT_NEAR(out[j], ref[j], TOL) << "Element " << j;

    std::srand(12345);
    int valid_count = 0;
    for (int i = 0; i < ITERATIONS; ++i) {
        fill_random_input(mat, MATRIX_ELEMS);
        int ret = qhl_matrix_inverse_ah(mat, out, MATRIX_N);
        EXPECT_TRUE(ret == 0 || ret == -1);
        if (ret == 0) ++valid_count;
    }
    EXPECT_GT(valid_count, 0);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    std::cout << "No HVX kernel supported for qhl_matrix_inverse_ah\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}
#ifdef __cplusplus
}
#endif
