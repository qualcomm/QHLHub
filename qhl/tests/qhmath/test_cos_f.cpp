#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_cos_f.c:
 * -------------------------------------------------
 * Original logic tested qhmath_cos_f with:
 *   - Positive cases (valid inputs)
 *   - Typical flow (range of values, special constants)
 *   - Boundary checks (zero, infinities, NaN)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a loop inside a TEST case that
 *                     calls qhmath_cos_f for each input and checks
 *                     the result with EXPECT_FLOAT_EQ / EXPECT_TRUE(isnan).
 *   - Test data arrays -> Kept as static const C++ arrays.
 *   - No invalid‑pointer tests were present (cos_f takes a float, not a pointer).
 */

#include "qhmath.h"
#include <cmath>
#include <cstddef>
#include <gtest/gtest.h>

// ---------------------------------------------------------------------------
// Test vectors (mirrored from the original C test file)
// ---------------------------------------------------------------------------
static const float test_inputs[] = {
    -0.0f,
    +0.0f,
    -INFINITY,
    +INFINITY,
    NAN,
    static_cast<float>(M_PI),
    static_cast<float>(-M_PI),
    static_cast<float>(M_PI_2),
    static_cast<float>(-M_PI_2),
    static_cast<float>(M_PI_4),
    static_cast<float>(-M_PI_4),
    5000000.0f,
    18.1f,
};

static const float test_expected_outputs[] = {
    1.0f,
    1.0f,
    NAN,
    NAN,
    NAN,
    -1.0f,
    -1.0f,
    0.0f,
    -0.0f,
    static_cast<float>(M_SQRT1_2),
    static_cast<float>(M_SQRT1_2),
    -0.2153249f,
    0.7319918f,
};

static constexpr std::size_t TEST_INPUTS_CNT =
    sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two floats taking NaN into account
// ---------------------------------------------------------------------------
static void ExpectFloatEqualOrNaN(float actual, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual))
            << "Expected NaN, got " << actual;
    } else {
        // Use a tight tolerance because the reference values are
        // pre‑computed with high precision.
        EXPECT_NEAR(actual, expected, 1e-5f);
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhmath_cos_f
// ---------------------------------------------------------------------------
TEST(QhmathCosF, Accuracy) {
    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float input  = test_inputs[i];
        float expect = test_expected_outputs[i];
        float result = qhmath_cos_f(input);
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
