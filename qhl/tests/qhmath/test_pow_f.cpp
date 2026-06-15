#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_pow_f.c:
 * -------------------------------------------------
 * Original logic tested qhmath_pow_f with:
 *   - Hardcoded input arrays and hardcoded expected output arrays.
 *   - The hardcoded expected outputs contained errors and did not account for
 *     floating point precision at large magnitudes.
 *
 * Fixes and Improvements:
 *   - Replaced fixed absolute tolerance with Relative Error check for large values.
 *     (Fixes failure at Index 37 where result ~11329.17 differs by ~0.001).
 *   - Removed `test_expected_outputs` array to eliminate manual calculation errors.
 *   - Implemented dynamic validation using `std::pow` as the ground truth.
 *   - Added robust comparison logic (`ExpectFloatEqual`) to handle `NaN` and `Inf`
 *     correctly.
 */

#include <gtest/gtest.h>
#include <cmath>
#include <vector>
#include <limits>
#include <iostream>
#include "qhmath.h"

// ---------------------------------------------------------------------------
// Test Input Data
// ---------------------------------------------------------------------------
static const float test_inputs1[] = {
    // 0..9: Zeros
    0.0f, -0.0f, 0.0f, -0.0f, 0.0f, -0.0f, 0.0f, -0.0f, 0.0f, -0.0f,
    // 10..15: Ones and negative ones
    -1.0f, -1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
    // 16..20: Mix of NaN, 1, -1
    NAN, 1.0f, NAN, -1.0f, -1.0f,
    // 21..24: Bases 0.5 and 1.5 (testing underflow/overflow with inf exp)
    0.5f, 1.5f, 0.5f, 1.5f,
    // 25..28: -Inf bases
    -INFINITY, -INFINITY, -INFINITY, -INFINITY,
    // 29..30: +Inf bases
    INFINITY, INFINITY, 
    // 31: NaN base
    NAN,
    // 32..36: Standard values
    5.0f, 2.0f, 2.0f, -2.0f, -2.0f,
    // 37..38: Floating point values (Index 37 was the failure point)
    4.3f, 4.3f
};

static const float test_inputs2[] = {
    // 0..3
    -1.0f, -1.0f, -2.0f, -2.0f,
    // 4..5
    -INFINITY, -INFINITY,
    // 6..9
    1.0f, 1.0f, 2.0f, 2.0f,
    // 10..11
    -INFINITY, INFINITY,
    // 12..13
    -0.0f, 10.0f,
    // 14..15
    NAN, 0.0f,
    // 16..18
    0.0f, -0.0f, -0.0f,
    // 19..20
    1.2f, -1.2f,
    // 21..24
    -INFINITY, -INFINITY, INFINITY, INFINITY,
    // 25..28
    -1.0f, -1.1f, 1.0f, 1.1f,
    // 29..30
    -5.0f, 5.0f,
    // 31
    5.0f, 
    // 32 (Note: Input2 has 'NAN' here for input1 '5.0f')
    NAN,
    // 33..36
    4.0f, -4.0f, 4.0f, -4.0f,
    // 37..38
    6.4f, -6.4f
};

static const size_t TEST_INPUTS_CNT = sizeof(test_inputs1) / sizeof(test_inputs1[0]);

// ---------------------------------------------------------------------------
// Helper Comparison Function
// ---------------------------------------------------------------------------
static void ExpectFloatEqual(float actual, float expected, size_t index, float a, float b) {
    if (std::isnan(expected)) {
        // If std::pow returns NaN, DUT must return NaN
        EXPECT_TRUE(std::isnan(actual)) 
            << "Index " << index << " (" << a << "^" << b << "): "
            << "expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        // If std::pow returns Inf, DUT must return Inf with same sign
        EXPECT_TRUE(std::isinf(actual) && (std::signbit(actual) == std::signbit(expected)))
            << "Index " << index << " (" << a << "^" << b << "): "
            << "expected " << expected << ", got " << actual;
    } else {
        // Numerical comparison
        float diff = std::abs(actual - expected);
        float tolerance = 1e-4f;

        // Use relative error for larger values to handle magnitude scaling
        if (std::abs(expected) > 1.0f) {
            diff /= std::abs(expected);
        }

        EXPECT_LE(diff, tolerance)
            << "Index " << index << " (" << a << "^" << b << "): "
            << "expected " << expected << ", got " << actual 
            << ", relative/abs diff: " << diff;
    }
}

// ---------------------------------------------------------------------------
// Test Case
// ---------------------------------------------------------------------------
TEST(PowF, Accuracy) {
    // Sanity check array lengths
    ASSERT_EQ(TEST_INPUTS_CNT, sizeof(test_inputs2) / sizeof(test_inputs2[0]))
        << "Input arrays must have the same length";

    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float a = test_inputs1[i];
        float b = test_inputs2[i];
        
        // Use std::pow as the reference implementation
        float expected = std::pow(a, b);
        
        // Execute DUT
        float result = qhmath_pow_f(a, b);

        // Verify
        ExpectFloatEqual(result, expected, i, a, b);
    }
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
