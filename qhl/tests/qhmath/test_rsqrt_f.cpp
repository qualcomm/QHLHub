#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_rsqrt_f.c:
 * ------------------------------------------------
 * Original logic tested qhmath_rsqrt_f with:
 *   - Positive cases (valid scalar inputs)
 *   - Typical flow (range of values including infinities, NaN, very small/large numbers)
 *   - Boundary checks (zero, negative numbers, extreme magnitudes)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a loop inside a TEST case that calls qhmath_rsqrt_f
 *   - Test data arrays (test_inputs, test_expected_outputs) are kept as static const arrays
 *   - Comparison logic -> Replaced by EXPECT_TRUE / EXPECT_FLOAT_EQ / EXPECT_NEAR as appropriate
 */

#include "qhmath.h"
#include "gtest/gtest.h"
#include <cmath>
#include <cstddef>

// ---------------------------------------------------------------------------
// Test data (mirrors the original C test file)
// ---------------------------------------------------------------------------
static const float test_inputs[] = {
    -INFINITY,
    -0.0f,
    +0.0f,
    +INFINITY,
    NAN,
    -1.0f,
    1.0f,
    0.25f,
    0.01f,
    0.0000000001f,
    std::numeric_limits<float>::max(),  // largest finite float,
    2.7009994983673094e-26f,
    3.9009983539581301e-23f,
    1.0010000467300415f,
};

static const float test_expected_outputs[] = {
    NAN,                     // sqrt of -inf -> NaN
    NAN,                     // sqrt of -0.0 -> NaN (reciprocal sqrt undefined)
    INFINITY,                // sqrt of +0.0 -> +inf (1/0)
    +0.0f,                   // sqrt of +inf -> 0
    NAN,                     // sqrt of NaN -> NaN
    NAN,                     // sqrt of -1.0 -> NaN
    1.0f,                    // 1/sqrt(1) = 1
    2.0f,                    // 1/sqrt(0.25) = 2
    10.0f,                   // 1/sqrt(0.01) = 10
    100000.0f,               // 1/sqrt(1e-10) = 1e5
    5.421010862427522e-20f,   // 1/sqrt(FLT_MAX) ≈ 5.421010862427522e-20f
    6.0846800713407627e+12f, // pre‑computed reference
    1.6010766228071249e+11f,
    9.9950035135775694e-01f,
};

static const std::size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two floating‑point values respecting NaN/Inf semantics
// ---------------------------------------------------------------------------
static void ExpectFloatEqual(float actual, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        EXPECT_TRUE(std::isinf(actual) && (std::signbit(actual) == std::signbit(expected)))
            << "Expected " << (std::signbit(expected) ? "-Inf" : "+Inf")
            << ", got " << actual;
    } else {
        // Use a relative tolerance for non‑special values.
        const float rel_tol = 1e-5f;
        EXPECT_NEAR(actual, expected, std::fabs(expected) * rel_tol + 1e-7f);
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhmath_rsqrt_f
// ---------------------------------------------------------------------------
TEST(RsqrtF, Accuracy) {
    ASSERT_EQ(TEST_INPUTS_CNT, sizeof(test_expected_outputs) / sizeof(test_expected_outputs[0]))
        << "Input and expected output arrays must have the same length";

    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float inp = test_inputs[i];
        float expected = test_expected_outputs[i];
        float result = qhmath_rsqrt_f(inp);
        ExpectFloatEqual(result, expected);
    }
}

// ---------------------------------------------------------------------------
// Main entry point for GoogleTest
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
