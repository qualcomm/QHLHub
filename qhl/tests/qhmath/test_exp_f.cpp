#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_exp_f.c:
 * -------------------------------------------------
 * Original logic tested qhmath_exp_f with a fixed set of inputs
 * and expected outputs using the TEST_FUN_F1 macro.
 *
 * Coverage preserved:
 *   - Positive cases (valid inputs covering zero, infinities, NaN,
 *     typical values, and large magnitudes)
 *   - Boundary checks for special floating‑point values
 *
 * Macro replacements:
 *   - TEST_FUN_F1 -> explicit loop inside a TEST case
 *   - Expected value comparison -> EXPECT_NEAR for finite numbers,
 *     EXPECT_TRUE(isnan) / EXPECT_TRUE(isinf) for special cases
 */

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include "qhmath.h"

static const float test_inputs[] = {
    -0.0f,
    +0.0f,
    -INFINITY,
    INFINITY,
    NAN,
    static_cast<float>(M_LN2),
    static_cast<float>(M_LN10),
    1.0f,
    10.0f,
    -10.0f,
};

static const float test_expected_outputs[] = {
    1.0f,
    1.0f,
    0.0f,
    INFINITY,
    NAN,
    2.0f,
    10.0f,
    static_cast<float>(M_E),
    22026.465794806703f,
    0.000045399929762484875f,
};

static const std::size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// Helper to compare two floating‑point numbers with a reasonable tolerance.
static void ExpectNearOrSpecial(float actual, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        EXPECT_TRUE(std::isinf(actual) && (actual > 0) == (expected > 0))
            << "expected " << (expected > 0 ? "INF" : "-INF") << ", got " << actual;
    } else {
        // Use a relative tolerance of 1e-5 plus an absolute floor.
        const float abs_tol = 1e-5f;
        const float rel_tol = 1e-5f * std::fabs(expected);
        const float tolerance = std::max(abs_tol, rel_tol);
        EXPECT_NEAR(actual, expected, tolerance)
            << "input produced unexpected result";
    }
}

// Test suite for qhmath_exp_f accuracy.
TEST(QhmathExpF, Accuracy) {
    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float input  = test_inputs[i];
        float expect = test_expected_outputs[i];
        float result = qhmath_exp_f(input);
        ExpectNearOrSpecial(result, expect);
    }
}

// Stand‑alone entry point for the test binary.
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
