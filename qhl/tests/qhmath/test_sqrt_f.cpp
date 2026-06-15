#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_sqrt_f.c:
 * ------------------------------------------------
 * Original logic tested qhmath_sqrt_f with:
 *   - Invalid inputs (none for scalar sqrt)
 *   - Positive cases (valid float inputs)
 *   - Typical flow (range of normal, subnormal, negative, infinities, NaN)
 *   - Boundary checks (zero, -0.0, very large values)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a TEST case that iterates over the
 *                     input/expected arrays and uses EXPECT_* assertions.
 *   - NaN/Infinity handling -> Replaced by explicit std::isnan /
 *                               std::isinf checks.
 *   - Floating‑point tolerance -> Replaced by EXPECT_NEAR with a small epsilon.
 */

#include <cmath>
#include <cfloat>
#include <cstdint>
#include <cstring>
#include "qhmath.h"
#include "gtest/gtest.h"

static const float test_inputs[] = {
    -INFINITY,
    -0.0f,
    +0.0f,
    +INFINITY,
    NAN,
    -81.0f,
    -1.0f,
    1.0f,
    2.0f,
    9.0f,
    81.0f,
    0.25f,
    0.01f,
    0.000001f,
    0.0000000001f,
    std::numeric_limits<float>::max(),  // largest finite float,
};

static const float test_expected_outputs[] = {
    NAN,
    -0.0f,
    +0.0f,
    +INFINITY,
    NAN,
    NAN,
    NAN,
    1.0f,
    1.4142135623730950488016887242097f,
    3.0f,
    9.0f,
    0.5f,
    0.1f,
    0.001f,
    0.00001f,
    std::sqrt(std::numeric_limits<float>::max()),  // finite
};

static constexpr size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// Helper to compare two floats respecting NaN/Inf and sign of zero.
static void ExpectFloatEqual(float actual, float expected, float tol = 1e-5f) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        EXPECT_TRUE(std::isinf(actual) && ((expected > 0) == (actual > 0)))
            << "expected " << (expected > 0 ? "+Inf" : "-Inf")
            << ", got " << actual;
    } else if (expected == 0.0f && std::signbit(expected) != std::signbit(actual)) {
        // Preserve sign of zero
        EXPECT_EQ(std::signbit(actual), std::signbit(expected))
            << "sign of zero mismatch: expected " << (std::signbit(expected) ? "-0.0" : "+0.0")
            << ", got " << (std::signbit(actual) ? "-0.0" : "+0.0");
    } else {
        EXPECT_NEAR(actual, expected, tol)
            << "expected " << expected << ", got " << actual;
    }
}

// Test suite for qhmath_sqrt_f accuracy
TEST(SqrtF, Accuracy) {
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float in  = test_inputs[i];
        float ref = test_expected_outputs[i];
        float out = qhmath_sqrt_f(in);
        ExpectFloatEqual(out, ref);
    }
}

// Stand‑alone entry point (optional – GTest provides its own main if omitted)
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
