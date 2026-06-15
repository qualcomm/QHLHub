#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_h_vector_dot_ab.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_hvx_h_vector_dot_ab with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (full length, zero length)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8          -> fill_random_range_int8() helper
 *   - TEST_INVALID_INPUT_A2   -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_SCALAR_INT16 -> Manual call, EXPECT_EQ on return and output value
 *   - generate_ref_output     -> generate_ref_output() helper (scalar reference)
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include "qhblas_hvx.h"

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_int8_t {
    int8_t lo;
    int8_t hi;
};

static const range_int8_t ranges0[] = {
    { INT8_MIN, -50 },
    { -50,      50 },
    {  50,  INT8_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT8)                              */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int8(int8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        int32_t rnd = rand();                     // 0 .. RAND_MAX
        int32_t range = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        arr[i] = static_cast<int8_t>(r.lo + (rnd * range) / RAND_MAX);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                        */
/* -------------------------------------------------------------------------- */
static int32_t generate_ref_output(const int8_t *a, const int8_t *b, uint32_t size) {
    int32_t acc = 0;
    for (uint32_t i = 0; i < size; ++i) {
        acc += static_cast<int32_t>(a[i]) * static_cast<int32_t>(b[i]);
    }
    return acc << 1;   // same scaling as the HVX implementation
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class HVectorDotABTest : public ::testing::Test {
protected:
    int8_t  input_arr1[ARR_LEN];
    int8_t  input_arr2[ARR_LEN];
    int16_t output;          // scalar output from the function

    void SetUp() override {
        // Seed once per test run
        static bool seeded = false;
        if (!seeded) {
            std::srand(static_cast<unsigned>(std::time(nullptr)));
            seeded = true;
        }
        // Fill both input arrays with random values within the defined ranges
        fill_random_range_int8(input_arr1, ARR_LEN);
        fill_random_range_int8(input_arr2, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(HVectorDotABTest, InvalidInputs) {
    // 1) valid pointers, length == 0
    EXPECT_EQ(qhblas_hvx_h_vector_dot_ab(input_arr1, input_arr2, &output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_h_vector_dot_ab(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 3) first input NULL
    EXPECT_EQ(qhblas_hvx_h_vector_dot_ab(nullptr, input_arr2, &output, ARR_LEN), -1);

    // 4) second input NULL
    EXPECT_EQ(qhblas_hvx_h_vector_dot_ab(input_arr1, nullptr, &output, ARR_LEN), -1);

    // 5) both inputs NULL, length > 0
    EXPECT_EQ(qhblas_hvx_h_vector_dot_ab(nullptr, nullptr, &output, ARR_LEN), -1);

    // 6) both inputs NULL, length == 0
    EXPECT_EQ(qhblas_hvx_h_vector_dot_ab(nullptr, nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(HVectorDotABTest, ValidInput) {
    // Compute reference result using the scalar implementation
    int32_t ref = generate_ref_output(input_arr1, input_arr2, ARR_LEN);
    // Expected output stored in int16_t (may truncate, but original test expects exact match)
    int16_t expected_output = static_cast<int16_t>(ref);

    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_h_vector_dot_ab(input_arr1, input_arr2, &output, ARR_LEN), 0);

    // Verify the scalar output matches the reference
    EXPECT_EQ(output, expected_output);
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
