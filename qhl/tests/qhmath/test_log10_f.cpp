#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_log10_f.c:
 * ------------------------------------------------
 * Original logic tested qhmath_log10_f with:
 *   - Invalid inputs (N/A for scalar function)
 *   - Positive cases (valid scalar inputs)
 *   - Typical flow (range of values including special floats)
 *   - Boundary checks ( infinities, zeros, NaN )
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a loop inside a TEST case that calls
 *                     qhmath_log10_f for each input and checks the result.
 *   - test_inputs / test_expected_outputs -> Kept as static const arrays.
 *   - EXPECT_* checks -> Mapped to EXPECT_TRUE(isnan/inf) or EXPECT_NEAR
 *                        for finite expected values.
 */

#include "qhmath.h"
#include <gtest/gtest.h>
#include <cmath>
#include <cstddef>

// Test vectors copied from the legacy test file
static const float test_inputs[] = {
    -INFINITY,
    -0.0f,
    +0.0f,
    1.0f,
    -5.0f,
    +INFINITY,
    NAN,
    static_cast<float>(M_E),
    10.0f,
    10000.0f,
    1024.0f,
};

static const float test_expected_outputs[] = {
    NAN,
    -INFINITY,
    -INFINITY,
    0.0f,
    NAN,
    +INFINITY,
    NAN,
    static_cast<float>(M_LOG10E),
    1.0f,
    4.0f,
    3.010299956639811952137388947244930267681898814621085413104f,
};

static const size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// Helper to compare two floats respecting NaN and infinities
static void ExpectFloatEqual(float actual, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        EXPECT_TRUE(std::isinf(actual) && ((expected > 0) == (actual > 0)))
            << "Expected " << (expected > 0 ? "+Inf" : "-Inf")
            << ", got " << actual;
    } else {
        // Use a relative tolerance suitable for the magnitude of expected value
        const float abs_tol = 1e-5f;
        EXPECT_NEAR(actual, expected, abs_tol)
            << "Expected " << expected << ", got " << actual;
    }
}

// Test suite for qhmath_log10_f
TEST(Log10F, Accuracy) {
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float input = test_inputs[i];
        float expected = test_expected_outputs[i];
        float result = qhmath_log10_f(input);
        ExpectFloatEqual(result, expected);
    }
}

// Stand‑alone entry point (optional, works with gtest runner)
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
