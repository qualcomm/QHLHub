#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_w_vector_self_min_aw.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_w_vector_self_min_aw with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, length = ARR_LEN)
 *   - Typical flow (random integer ranges)
 *   - Boundary checks (minimum value across the whole array)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT32          -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A1    -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_SCALAR_INT16  -> Call function, compare return code and output
 *   - generate_ref_output       -> generate_ref_min() helper (scalar reference)
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <algorithm>
#include "qhmath.h"
#include "qhblas_hvx.h"

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper range definition (mirrors range_int32_t from legacy code)          */
/* -------------------------------------------------------------------------- */
struct range_int32_t {
    int32_t lo;
    int32_t hi;
};

static const range_int32_t ranges0[] = {
    { -200000, -10000 },
    { -10000,  -1000 },
    { -1000,    1000 },
    {  1000,   10000 },
    { 10000,   200000 }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (replaces INIT_INPUT_INT32)                            */
/* -------------------------------------------------------------------------- */
static void fill_random_range(int32_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int32_t &r = ranges0[i % RANGE_CNT0];
        int32_t rnd = static_cast<int32_t>(rand());
        // Scale rnd to [0, RAND_MAX] then to [lo, hi]
        double scale = static_cast<double>(rnd) / static_cast<double>(RAND_MAX);
        arr[i] = static_cast<int32_t>(r.lo + scale * (r.hi - r.lo));
    }
}

/* -------------------------------------------------------------------------- */
/* Reference minimum computation (mirrors generate_ref_output)               */
/* -------------------------------------------------------------------------- */
static int32_t generate_ref_min(const int32_t *arr, uint32_t size) {
    if (size == 0) return 0; // undefined, but never called with size==0 in valid case
    int32_t min_val = arr[0];
    for (uint32_t i = 1; i < size; ++i) {
        if (arr[i] < min_val) min_val = arr[i];
    }
    return min_val;
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class WVectorSelfMinAWTest : public ::testing::Test {
protected:
    int32_t input_arr[ARR_LEN];
    int32_t output;   // scalar output as per legacy test

    void SetUp() override {
        // Populate input array with random values within defined ranges
        fill_random_range(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries in test_data with expect_res = -1)   */
/* -------------------------------------------------------------------------- */
TEST_F(WVectorSelfMinAWTest, InvalidInputs) {
    // 1) length == 0, valid pointers
    EXPECT_EQ(qhblas_hvx_w_vector_self_min_aw(input_arr, &output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_w_vector_self_min_aw(input_arr, nullptr, ARR_LEN), -1);

    // 3) both output NULL and length == 0
    EXPECT_EQ(qhblas_hvx_w_vector_self_min_aw(input_arr, nullptr, 0), -1);

    // 4) input pointer NULL, valid output
    EXPECT_EQ(qhblas_hvx_w_vector_self_min_aw(nullptr, &output, ARR_LEN), -1);

    // 5) input pointer NULL, length == 0
    EXPECT_EQ(qhblas_hvx_w_vector_self_min_aw(nullptr, &output, 0), -1);

    // 6) both pointers NULL, length > 0
    EXPECT_EQ(qhblas_hvx_w_vector_self_min_aw(nullptr, nullptr, ARR_LEN), -1);

    // 7) both pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_w_vector_self_min_aw(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(WVectorSelfMinAWTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_w_vector_self_min_aw(input_arr, &output, ARR_LEN), 0);

    // Compute reference minimum and compare
    int32_t ref_min = generate_ref_min(input_arr, ARR_LEN);
    EXPECT_EQ(output, ref_min) << "Output does not match reference minimum";
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone test runner (optional)                                         */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
