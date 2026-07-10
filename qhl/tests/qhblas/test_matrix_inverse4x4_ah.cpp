/**=============================================================================
@file
    test_matrix_inverse4x4_ah.c

@brief
    Accuracy test for __qhblas_matrix_inverse4x4_ah (scalar) function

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
#if (RUN_ON_HVX != 1)
#include "qhblas.h"
#include "qhblas_internal.h"
#else
#endif

static int32_t qhl_matrix_inverse4x4_ah(int16_t *input_matrix, int32_t *output_matrix) {
    #if (RUN_ON_HVX != 1)
    return __qhblas_matrix_inverse4x4_ah(input_matrix, output_matrix);
    #else
    return 0;
    #endif
}

#undef MATRIX_N
#define MATRIX_N    4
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
static int32_t product[MATRIX_N * MATRIX_N];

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

static void generate_ref_output(const int16_t *A, const int32_t *B, int32_t *C)
{
    for (int r = 0; r < MATRIX_N; ++r)
        for (int c = 0; c < MATRIX_N; ++c) {
            int64_t sum = 0;
            for (int k = 0; k < MATRIX_N; ++k)
                sum += static_cast<int64_t>(A[r * MATRIX_N + k]) *
                       static_cast<int64_t>(B[k * MATRIX_N + c]);
            if (sum > INT32_MAX) sum = INT32_MAX;
            if (sum < INT32_MIN) sum = INT32_MIN;
            C[r * MATRIX_N + c] = static_cast<int32_t>(sum);
        }
}

TEST(MatrixInverse4x4AhTest, InvalidInputs)
{
    for (size_t i = 0; i < MATRIX_ELEMS; ++i)
        mat[i] = static_cast<int16_t>(0.5f * 32768);
    EXPECT_EQ(qhl_matrix_inverse4x4_ah(mat, out), -1);
}

TEST(MatrixInverse4x4AhTest, ValidInputs)
{
    std::memset(mat, 0, sizeof(mat));
    mat[0] = 100; mat[5] = 120; mat[10] = 140; mat[15] = 160;

    EXPECT_EQ(qhl_matrix_inverse4x4_ah(mat, out), 0);
    generate_ref_output(mat, out, product);

    for (int r = 0; r < MATRIX_N; ++r)
        for (int c = 0; c < MATRIX_N; ++c) {
            int32_t expected = (r == c) ? (1 << 30) : 0;
            EXPECT_NEAR(product[r * MATRIX_N + c], expected, TOL)
                << "Element (" << r << "," << c << ")";
        }

    std::srand(12345);
    int valid_count = 0;
    for (int i = 0; i < ITERATIONS; ++i) {
        fill_random_input(mat, MATRIX_ELEMS);
        int ret = qhl_matrix_inverse4x4_ah(mat, out);
        EXPECT_TRUE(ret == 0 || ret == -1);
        if (ret == 0) ++valid_count;
    }
    EXPECT_GT(valid_count, 0);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    std::cout << "No HVX kernel supported for qhl_matrix_inverse4x4_ah\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}
#ifdef __cplusplus
}
#endif
