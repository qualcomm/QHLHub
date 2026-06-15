#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_sinh_f.c:
 * -------------------------------------------------
 * Original logic tested qhmath_sinh_f with:
 *   - Positive cases (valid inputs)
 *   - Typical flow (range of values, including special floats)
 *   - Boundary checks (INFINITY, -INFINITY, NAN)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a loop inside a TEST case that calls
 *                     qhmath_sinh_f for each input and compares the result
 *                     with the expected value using appropriate GTest assertions.
 *   - Arrays of inputs/expected outputs are kept as static const data.
 *   - Special‑case checks for INF/NAN are performed with std::isinf and
 *                     std::isnan instead of direct equality.
 */

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include "qhmath.h"

// ---------------------------------------------------------------------------
// Test data (mirrors the original C test file)
// ---------------------------------------------------------------------------
static const float test_inputs[] = {
    0.0f,
    -0.0f,
    0.0001f,
    -0.0001f,
    0.9f,
    -0.9f,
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
    0.0f,
    -0.0f,
    0.0001f,
    -0.0001f,
    1.0265167f,
    -1.0265167f,
    12077476.0f,
    -12077476.0f,
    INFINITY,
    -INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    -INFINITY,
    NAN,
};

static const std::size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two floats taking NaN/Inf into account
// ---------------------------------------------------------------------------
static void ExpectFloatEqual(float actual, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        EXPECT_TRUE(std::isinf(actual)) << "Expected Inf, got " << actual;
        if (expected > 0) {
            EXPECT_GT(actual, 0) << "Expected +Inf, got " << actual;
        } else {
            EXPECT_LT(actual, 0) << "Expected -Inf, got " << actual;
        }
    } else {
        // For normal numbers a relative tolerance of 1e-5 is sufficient for
        // single‑precision sinh; adjust if tighter accuracy is required.
        EXPECT_NEAR(actual, expected, 1e-5f);
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhmath_sinh_f
// ---------------------------------------------------------------------------
TEST(SinhF, Accuracy) {
    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float input  = test_inputs[i];
        float expect = test_expected_outputs[i];
        float result = qhmath_sinh_f(input);
        ExpectFloatEqual(result, expect);
    }
}

// ---------------------------------------------------------------------------
// Main entry point for standalone execution
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
