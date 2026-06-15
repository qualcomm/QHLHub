#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_ceil_f.c:
 * ------------------------------------------------
 * Original logic tested qhmath_ceil_f with:
 *   - Positive cases (valid inputs)
 *   - Typical flow (range of values, including special floats)
 *   - Boundary checks (INF, -INF, NaN, large magnitude numbers)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a loop that calls qhmath_ceil_f on each
 *                    element of the static input array and compares the
 *                    result with the static expected‑output array.
 *   - Reference generation -> The expected results are already provided in
 *                             test_expected_outputs[].
 *   - Assertions -> EXPECT_FLOAT_EQ for normal numbers, EXPECT_TRUE(isnan)
 *                   for NaN, and direct comparison for infinities.
 */

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include "qhmath.h"

static const float test_inputs[] = {
     0.0000000f,
    -0.0000000f,
     INFINITY,
    -INFINITY,
     NAN,
    -512.0004880f,
     512.0004880f,
    -88.0449830f,
     88.0449830f,
    -0.9375000f,
     0.9375000f,
    -8.0668488f,
     4.3452396f,
    -8.3814335f,
    -6.5316734f,
     9.2670574f,
     0.6619859f,
    -0.4066039f,
     0.5617598f,
     0.7741523f,
    -0.6787637f,
     4176827.7500000f,
    -4176827.7500000f
};

static const float test_expected_outputs[] = {
     0.0000000f,
    -0.0000000f,
     INFINITY,
    -INFINITY,
     NAN,
    -512.0000000f,
     513.0000000f,
    -88.0000000f,
     89.0000000f,
    -0.0000000f,
     1.0000000f,
    -8.0000000f,
     5.0000000f,
    -8.0000000f,
    -6.0000000f,
     10.0000000f,
     1.0000000f,
    -0.0000000f,
     1.0000000f,
     1.0000000f,
    -0.0000000f,
     4176828.0000000f,
    -4176827.0000000f
};

static const std::size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// Helper to compare two floating‑point values taking NaN and infinities into account.
static void ExpectFloatEqual(float actual, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        EXPECT_EQ(std::signbit(expected), std::signbit(actual));
        EXPECT_TRUE(std::isinf(actual)) << "Expected " << expected << ", got " << actual;
    } else {
        // For normal numbers a tolerance of 1e-6 is sufficient for the ceil operation.
        EXPECT_NEAR(actual, expected, 1e-6f);
    }
}

// Test case: verify qhmath_ceil_f produces the expected results for the static dataset.
TEST(CeilF, Correctness) {
    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float input  = test_inputs[i];
        float expect = test_expected_outputs[i];
        float result = qhmath_ceil_f(input);
        ExpectFloatEqual(result, expect);
    }
}

// Entry point for the test binary.
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
