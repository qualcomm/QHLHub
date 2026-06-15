#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_cosh_f.c:
 * ------------------------------------------------
 * Original logic tested qhmath_cosh_f with:
 *   - Positive cases (valid inputs)
 *   - Typical flow (range of values, including very large, infinities, NaN)
 *   - Boundary checks (zero, very small numbers, sign handling)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a loop inside a TEST case that calls
 *                     qhmath_cosh_f for each input and compares the result.
 *   - EXPECT_* checks -> Implemented with EXPECT_FLOAT_EQ, EXPECT_NEAR,
 *                        and explicit NaN/Infinity handling.
 */

#include "qhmath.h"
#include <gtest/gtest.h>
#include <cmath>
#include <cstddef>
#include <cstdint>

// ---------------------------------------------------------------------------
// Test data (mirrors the original C test file)
// ---------------------------------------------------------------------------
static const float test_inputs[] = {
    0.0f,
   -0.0f,
    0.0001f,
   -0.0001f,
    0.31f,
   -0.31f,
    0.50012f,
   -0.50012f,
    17.0f,
   -17.0f,
    90.1234f,
   -90.1234f,
    190000.0f,
    2000000.0f,
    INFINITY,
   -INFINITY,
     NAN,
};

static const float test_expected_outputs[] = {
    1.0f,
    1.0f,
    1.0f,
    1.0f,
    1.0484360f,
    1.0484360f,
    1.1276885f,
    1.1276885f,
    12077476.0000000f,
    12077476.0000000f,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    NAN,
};

static const std::size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two floats taking NaN/Infinity into account
// ---------------------------------------------------------------------------
static void ExpectFloatEqual(float actual, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        EXPECT_TRUE(std::isinf(actual)) << "Expected Inf, got " << actual;
        // Preserve sign of infinity
        EXPECT_EQ(std::signbit(actual), std::signbit(expected))
            << "Infinity sign mismatch";
    } else {
        // Use a relative tolerance; for very large numbers an absolute tolerance
        // of 1e-3 is sufficient, otherwise use 1e-5 relative.
        float tolerance = (std::fabs(expected) > 1e6f) ? 1e-3f
                                                      : 1e-5f * std::fabs(expected);
        EXPECT_NEAR(actual, expected, tolerance);
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhmath_cosh_f
// ---------------------------------------------------------------------------
TEST(CoshF, Accuracy) {
    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float input  = test_inputs[i];
        float expect = test_expected_outputs[i];
        float result = qhmath_cosh_f(input);
        ExpectFloatEqual(result, expect);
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
