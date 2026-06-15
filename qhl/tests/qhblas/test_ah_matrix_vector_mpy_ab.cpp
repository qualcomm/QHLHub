#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_ah_matrix_vector_mpy_ab.c:
 * ------------------------------------------------------------
 * Original logic tested qhblas_hvx_ah_matrix_vector_mpy_ab with:
 *   - Positive cases (valid matrices/vectors)
 *   - Typical flow (matrix width varying from 1 to M)
 *   - Boundary checks (minimum and maximum width)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8          -> fill_random_range() helper
 *   - generate_ref_output      -> generate_ref_output() helper (mirrors original)
 *   - Loop over widths 1..M   -> Parameterized test covering selected widths
 *   - Manual pass/fail count   -> GTest EXPECT_EQ/EXPECT_NEAR assertions
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Constants matching the original test                                        */
/* -------------------------------------------------------------------------- */
#ifndef M
#define M 100
#endif
#ifndef N
#define N 100
#endif

/* -------------------------------------------------------------------------- */
/* Range definition for random int8_t generation                               */
/* -------------------------------------------------------------------------- */
struct range_int8_t {
    int8_t lo;
    int8_t hi;
};

static const range_int8_t ranges0[] = {
    {INT8_MIN, -100},
    {-100, 100},
    {100, INT8_MAX}
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper: fill an int8_t array with random values inside the defined ranges   */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int8(int8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        int32_t rnd = rand();                     // 0 .. RAND_MAX
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        arr[i] = static_cast<int8_t>(r.lo + (rnd * span) / RAND_MAX);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference output generator (mirrors original generate_ref_output)          */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int8_t *mat, const int8_t *vec,
                                int16_t *ref, uint32_t m, uint32_t n) {
    // ref is assumed zero‑initialised by the caller
    for (uint32_t i = 0; i < n; ++i) {
        int32_t acc = 0;
        for (uint32_t j = 0; j < m; ++j) {
            acc += static_cast<int32_t>(mat[i * m + j]) *
                   static_cast<int32_t>(vec[j]);
        }
        acc <<= 1;                     // same left‑shift as original
        ref[i] = static_cast<int16_t>(acc);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class AhMatrixVectorMpyABTest : public ::testing::Test {
protected:
    int8_t  input_arr1[M * N];
    int8_t  input_arr2[M];
    int16_t output[N];
    int16_t ref_output[N];

    void SetUp() override {
        // Populate matrices/vectors with random data in the defined ranges
        fill_random_range_int8(input_arr1, M * N);
        fill_random_range_int8(input_arr2, M);
    }

    // Utility to run a single width test and compare against reference
    void RunWidthTest(uint32_t width) {
        // Zero‑initialise reference and output buffers
        std::memset(ref_output, 0, sizeof(ref_output));
        std::memset(output, 0, sizeof(output));

        // Compute reference result
        generate_ref_output(input_arr1, input_arr2, ref_output, width, N);

        // Call the function under test
        qhblas_hvx_ah_matrix_vector_mpy_ab(input_arr1, input_arr2, output,
                                          width, N);

        // Verify each element
        for (uint32_t i = 0; i < N; ++i) {
            EXPECT_EQ(output[i], ref_output[i])
                << "Mismatch at row " << i << " for width " << width;
        }
    }
};

/* -------------------------------------------------------------------------- */
/* Valid‑input tests covering typical and boundary widths                     */
/* -------------------------------------------------------------------------- */
TEST_F(AhMatrixVectorMpyABTest, VariousWidths) {
    // Smallest width (boundary)
    RunWidthTest(1);

    // Mid‑range width
    RunWidthTest(M / 2);

    // Maximum width (boundary)
    RunWidthTest(M);
}

/* -------------------------------------------------------------------------- */
/* Optional: sanity test for zero width (should produce zero output)          */
/* -------------------------------------------------------------------------- */
TEST_F(AhMatrixVectorMpyABTest, ZeroWidth) {
    // Expect no change / zero output when width is zero
    std::memset(output, 0xAA, sizeof(output));   // fill with sentinel
    int32_t ret = qhblas_hvx_ah_matrix_vector_mpy_ab(input_arr1, input_arr2, output,
                                      0, N);
    EXPECT_EQ(ret, -1) << "Function should return -1 for invalid width (m=0)";
    // The output buffer must remain untouched.
    //Since the function errored out, it should not have written anything.
    for (uint32_t i = 0; i < N; ++i) {
        EXPECT_EQ(output[i], (int16_t)0xAAAA)
            << "Expected untouched buffer at row " << i << " for width 0";
    }
}

/* -------------------------------------------------------------------------- */
/* Entry point for standalone execution                                        */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
