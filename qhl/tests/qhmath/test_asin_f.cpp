#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_asin_f.c:
 * ------------------------------------------------
 * Original logic tested qhmath_asin_f with:
 *   - Invalid inputs (none for scalar float API)
 *   - Positive cases (valid scalar inputs)
 *   - Typical flow (range of normal, extreme, and special values)
 *   - Boundary checks (zero, infinities, NaN)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a GTest TEST case that iterates over inputs
 *   - Expected output array -> Kept as static const data and compared with EXPECT_NEAR / EXPECT_TRUE(isnan)
 *   - Loop over count -> Implemented via for‑loop inside the test
 */

#include "qhmath.h"
#include <gtest/gtest.h>
#include <cmath>
#include <cstddef>

// ---------------------------------------------------------------------------
// Test data (mirrors the original C test file)
// ---------------------------------------------------------------------------
static const float test_inputs[] = {
    -0.0f,
    +0.0f,
    -INFINITY,
    +INFINITY,
    NAN,
    1.5f,
    -1.5f,
    150.0f,
    -150.0f,
    0.5f,
    -0.5f,
    0.25f,
    -0.25f,
};

static const float test_expected_outputs[] = {
    -0.0f,
    +0.0f,
    NAN,
    NAN,
    NAN,
    NAN,
    NAN,
    NAN,
    NAN,
    0.5235987755982988730771072305465838140328615665625176f,
    -0.5235987755982988730771072305465838140328615665625176f,
    0.252680255142078653485657436993710972252193733096838f,
    -0.252680255142078653485657436993710972252193733096838f,
};

static const std::size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two floats taking NaN into account
// ---------------------------------------------------------------------------
static void ExpectFloatEqualOrNaN(float actual, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else {
        // Use a tight tolerance; the reference values are high‑precision.
        const float kTol = 1e-6f;
        EXPECT_NEAR(actual, expected, kTol)
            << "Actual: " << actual << " Expected: " << expected;
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhmath_asin_f
// ---------------------------------------------------------------------------
TEST(AsinF, ValidCases) {
    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float input  = test_inputs[i];
        float expect = test_expected_outputs[i];
        float result = qhmath_asin_f(input);

        // Special handling for signed zero: preserve sign bit
        if (expect == 0.0f && std::signbit(expect) != std::signbit(result)) {
            // If expected is -0.0, ensure result is also -0.0
            EXPECT_TRUE(std::signbit(result))
                << "Input " << input << ": expected signbit of zero to be "
                << std::signbit(expect) << ", got " << std::signbit(result);
        }

        ExpectFloatEqualOrNaN(result, expect);
    }
}

// ---------------------------------------------------------------------------
// Entry point for standalone execution
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
