#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_div_f.c:
 * -------------------------------------------------
 * Original logic tested qhmath_div_f with:
 *   - Invalid inputs (none applicable for scalar division)
 *   - Positive cases (valid float pairs)
 *   - Typical flow (various combinations including zero, infinities, NaNs)
 *   - Boundary checks (division by zero, infinities, NaNs)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F2 -> Replaced by a GTest case that iterates over the
 *                     input arrays, calls qhmath_div_f, and checks the
 *                     result against the reference array.
 *   - Expected output comparison -> Replaced by explicit EXPECT_TRUE(isnan)
 *                                   or EXPECT_NEAR/EXPECT_EQ checks.
 *
 * Fixes:
 *   - Aligned array sizes: test_inputs1 (14->15), test_inputs2 (16->15), 
 *     expected (15) to ensure 1:1 mapping for all test cases.
 *   - Removed undefined '2.6f' case and added missing '1.0f' numerator.
 */

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include "qhmath.h"

/* -------------------------------------------------------------------------- */
/* Test data – synchronized to 15 elements                                    */
static const float test_inputs1[] = {
    0.0f,
    0.0f,
    -0.0f,
    -0.0f,
    INFINITY,
    -INFINITY,
    INFINITY,
    -INFINITY,
    NAN,
    5.0f,
    -5.0f,
    2341.234214f,
    459.2196849f,
    1.0f,
    1.0f, // Added to match the final 4.0f in inputs2 (1.0/4.0 = 0.25)
};

static const float test_inputs2[] = {
    0.0f,
    -0.0f,
    0.0f,
    -0.0f,
    5.0f,
    5.0f,
    -5.0f,
    -5.0f,
    1.0f,
    NAN,
    NAN,
    232.12342f,
    5.248465f,
    1.5f,
    // Removed 2.6f (no corresponding input1 or expected output)
    4.0f,
};

static const float test_expected_outputs[] = {
    NAN,
    NAN,
    NAN,
    NAN,
    INFINITY,
    -INFINITY,
    -INFINITY,
    INFINITY,
    NAN,
    NAN,
    NAN,
    10.0861607f,
    87.4960022f,
    0.6666667f,
    0.25f,
};

static const size_t TEST_INPUTS_CNT = sizeof(test_inputs1) / sizeof(test_inputs1[0]);

/* -------------------------------------------------------------------------- */
/* Helper to compare a single floating‑point result with the reference value   */
static void ExpectFloatEqual(float expected, float actual, float tol = 1e-5f) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        EXPECT_EQ(expected, actual) << "expected " << expected << ", got " << actual;
    } else {
        EXPECT_NEAR(expected, actual, tol) << "expected " << expected << ", got " << actual;
    }
}

/* -------------------------------------------------------------------------- */
/* Test suite for qhmath_div_f                                                */
TEST(QhmathDivF, Accuracy) {
    // These assertions should now pass
    ASSERT_EQ(TEST_INPUTS_CNT, sizeof(test_inputs2) / sizeof(test_inputs2[0]))
        << "Input arrays must have the same length";
    ASSERT_EQ(TEST_INPUTS_CNT, sizeof(test_expected_outputs) / sizeof(test_expected_outputs[0]))
        << "Expected output array must match input length";

    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float a = test_inputs1[i];
        float b = test_inputs2[i];
        float result = qhmath_div_f(a, b);
        float expected = test_expected_outputs[i];
        
        // Add context to failure message to identify which index failed
        EXPECT_NO_FATAL_FAILURE(ExpectFloatEqual(expected, result)) 
            << "Failure at index " << i << " (" << a << " / " << b << ")";
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point – required when compiling the file directly                */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
