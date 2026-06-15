#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_b_vector_self_min_ab.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_b_vector_self_min_ab with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, valid output scalar)
 *   - Typical flow (random int8 ranges)
 *   - Boundary checks (min/max int8 values)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8          -> fill_random_int8() helper
 *   - TEST_INVALID_INPUT_A1   -> explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_SCALAR_INT16 -> explicit call, EXPECT_EQ on return, and value check
 *   - generate_ref_output      -> generate_ref_output() helper (scalar min)
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include <limits>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Configuration (mirrors original test environment)                         */
/* -------------------------------------------------------------------------- */
#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper range definition (matches range_int8_t from original headers)     */
/* -------------------------------------------------------------------------- */
struct range_int8_t {
    int8_t lo;
    int8_t hi;
};

/* -------------------------------------------------------------------------- */
/* Random ranges used for input generation                                   */
/* -------------------------------------------------------------------------- */
static const range_int8_t ranges0[] = {
    { std::numeric_limits<int8_t>::min(), static_cast<int8_t>(-50) },
    { static_cast<int8_t>(-50), static_cast<int8_t>(50) },
    { static_cast<int8_t>(50), std::numeric_limits<int8_t>::max() }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper: fill an int8 array with pseudo‑random values inside the ranges    */
/* -------------------------------------------------------------------------- */
static void fill_random_int8(int8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        // rand() yields [0, RAND_MAX]; map to [lo, hi] inclusive
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo) + 1;
        int32_t rnd = std::rand() % span;          // uniform within span
        arr[i] = static_cast<int8_t>(r.lo + rnd);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference implementation: scalar min of the vector                        */
/* -------------------------------------------------------------------------- */
static int8_t generate_ref_output(const int8_t *in, uint32_t size) {
    int8_t min_val = in[0];
    for (uint32_t i = 0; i < size; ++i) {
        if (in[i] < min_val) min_val = in[i];
    }
    return min_val;
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class BVectorSelfMinABTest : public ::testing::Test {
protected:
    int8_t input_arr[ARR_LEN];
    int8_t output;   // scalar output from the function under test

    void SetUp() override {
        // Seed once per test run for reproducibility if desired
        std::srand(static_cast<unsigned>(std::time(nullptr)));
        fill_random_int8(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries where expect_res == -1)               */
/* -------------------------------------------------------------------------- */
TEST_F(BVectorSelfMinABTest, InvalidInputs) {
    // 1) length == 0 (valid pointers)
    EXPECT_EQ(qhblas_hvx_b_vector_self_min_ab(input_arr, &output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_b_vector_self_min_ab(input_arr, nullptr, ARR_LEN), -1);

    // 3) both output NULL and length == 0
    EXPECT_EQ(qhblas_hvx_b_vector_self_min_ab(input_arr, nullptr, 0), -1);

    // 4) input pointer NULL, valid output
    EXPECT_EQ(qhblas_hvx_b_vector_self_min_ab(nullptr, &output, ARR_LEN), -1);

    // 5) input NULL, length == 0
    EXPECT_EQ(qhblas_hvx_b_vector_self_min_ab(nullptr, &output, 0), -1);

    // 6) both pointers NULL, length > 0
    EXPECT_EQ(qhblas_hvx_b_vector_self_min_ab(nullptr, nullptr, ARR_LEN), -1);

    // 7) both pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_b_vector_self_min_ab(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(BVectorSelfMinABTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_b_vector_self_min_ab(input_arr, &output, ARR_LEN), 0);

    // Compute reference result and compare
    int8_t ref = generate_ref_output(input_arr, ARR_LEN);
    EXPECT_EQ(output, ref) << "Scalar min mismatch";
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone test runner (optional – required if compiled directly)        */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
