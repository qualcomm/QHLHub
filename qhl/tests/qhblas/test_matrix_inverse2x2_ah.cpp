#if RUN_ON_HVX == 1
int main() { return 0; }
#else
// GTest wrapper for __qhblas_matrix_inverse2x2_ah (fixed-point 2x2 inverse).
// Minimal changes from the original C test: same constants, macros, buffers, and flow.
// Source basis: test_matrix_inverse2x2_ah.c  (QTI internal)
// Keeps: MATRIX_N=2, TOL=107374182 (≈0.1 in Q format), randomized loop, and explicit singular check.

#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>

#include <hexagon_protos.h>
#ifdef __cplusplus
extern "C" {
#endif
#include "qhmath.h"
#include "qhblas.h"
#include "qhblas_test.h"
#include "qhblas_internal.h"
#ifdef __cplusplus
}
#endif
#undef  MATRIX_N
#define MATRIX_N 2

// Keep TOL override exactly as in the original: 107374182 represents 0.1 in Q-format
#undef  TOL
#define TOL 107374182  // representing 0.1

// Same ranges and global buffers as original
range_uint16_t ranges0[] = {
    { static_cast<uint16_t>INT16_MIN,  static_cast<uint16_t>(-1000) },
    { static_cast<uint16_t>(-1000),   static_cast<uint16_t>(-100) },
    {      static_cast<uint16_t>(-100),    static_cast<uint16_t>(100) },
    {       static_cast<uint16_t>(100),   static_cast<uint16_t>(1000) },
    {      static_cast<uint16_t>(1000), static_cast<uint16_t>(INT16_MAX) }
};

int16_t input_data [MATRIX_N * MATRIX_N];
int32_t output_data[MATRIX_N * MATRIX_N];
int32_t check_data [MATRIX_N * MATRIX_N];

int32_t number_of_errors;     // set by VALIDATE_MATRIX_INVERSE_H
int32_t check_flag;
int32_t w;
int32_t total_number_of_errors;
int32_t number_singular;

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range_uint16_t))

TEST(MatrixInverse2x2_AH, RandomAndSingular)
{
    total_number_of_errors = 0;
    number_singular        = 0;

    // Randomized trials (mirrors original)
    for (w = 0; w < NUMBER_OF_MATRIX_ITERATIONS; ++w) {
        // initialize matrix contents (macro fills input_data)
        TEST_AH3_INIT_INPUT(0, MATRIX_N * MATRIX_N);

        // DUT
        check_flag = __qhblas_matrix_inverse2x2_ah(input_data, output_data);
        if (check_flag == 0) {
            // A * inv(A) -> check_data, then validate against Identity with TOL
            MATRIX_MULTIPLY(input_data, output_data, check_data, MATRIX_N);
            VALIDATE_MATRIX_INVERSE_H(check_data, MATRIX_N, TOL);
            total_number_of_errors += number_of_errors;  // macro populates number_of_errors
        } else {
            number_singular += 1;
        }
    }

    // If random loop produced no singular, explicitly try a known singular-ish pattern
    if (number_singular == 0) {
        w = w + 1;  // matches the original style
        for (int32_t i = 0; i < MATRIX_N * MATRIX_N; ++i) {
            // Original uses (int16_t)(0.5 * 32768) => 16384
            input_data[i] = static_cast<int16_t>(0.5 * 32768);
        }
        if (__qhblas_matrix_inverse2x2_ah(input_data, output_data) == -1) {
            number_singular += 1;
        }
    }

    // Assertions equivalent to original PASS/FAIL print
    EXPECT_EQ(total_number_of_errors, 0)
        << "Validation reported " << total_number_of_errors
        << " error(s) across " << NUMBER_OF_MATRIX_ITERATIONS << " iteration(s).";
    EXPECT_GE(number_singular, 1)
        << "Expected at least one singular matrix to be detected (random or forced).";
}

// Minimal GTest runner
int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
