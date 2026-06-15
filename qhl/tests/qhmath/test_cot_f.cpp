#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_cot_f.c:
 * -------------------------------------------------
 * Original logic tested qhmath_cot_f with:
 *   - Invalid inputs (NaN, zero, -0.0)
 *   - Positive cases (various finite values)
 *   - Typical flow (random ranges / equivalence)
 *   - Boundary checks (very large magnitudes)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a loop inside a TEST case that
 *                     calls qhmath_cot_f for each input and checks
 *                     the result against the reference array.
 *   - Reference generation (static test_expected_outputs) -> Kept as
 *                     static const array and compared with EXPECT_NEAR /
 *                     EXPECT_TRUE(isnan) / EXPECT_TRUE(isinf).
 *   - No explicit SetUp/tear‑down needed; inputs are constant.
 */

#include "qhmath.h"
#include <gtest/gtest.h>
#include <cmath>
#include <cstddef>

// ---------------------------------------------------------------------------
// Test data (copied from the original legacy test)
static const float test_inputs[] = {
    NAN,
    0.0f,
    -0.0f,
    0.7f,
    -0.7f,
    static_cast<float>(M_PI_4), // pi/4
    0.0001f,
    190000.0f,
    2000000.0f,
    1.6101720e+0f,
    6.5081270e-1f,
    9.6070570e-1f,
    -1.4619480e+0f,
    1.0555760e+0f,
    6.5191730e-1f,
    1.3674480e+0f,
    -2.1763320e+0f,
    1.9753620e-1f,
    7.0250490e-1f,
    -9.3572910e+1f,
    -5.8672100e+1f,
    1.8013090e+2f,
    2.0801900e+1f,
    -1.4519180e+2f,
    4.1483930e+1f,
    7.5153370e+1f,
    8.8144220e+1f,
    1.8425780e+1f,
    4.1441680e+1f,
    -9.3973240e+1f,
    1.2997560e+1f,
    -1.7563500e+1f,
    -5.0899510e+1f,
    2.7882770e+1f,
    4.4369480e+1f,
    -1.3889530e+2f,
    2.5465690e+1f,
    -1.6252680e+0f,
    -9.5459260e+1f,
};

static const float test_expected_outputs[] = {
    NAN,
    INFINITY,
    -INFINITY,
    1.1872419f,
    -1.1872419f,
    0.9999999f,
    10000.0f,
    -2.4885175f,
    -1.1514299f,
    -0.0393961f,
    1.3132191f,
    0.6990537f,
    -0.1092802f,
    0.5662326f,
    1.3102139f,
    0.2061984f,
    0.6922944f,
    4.996346f,
    1.1812241f,
    1.2496613f,
    0.6167379f,
    0.5602419f,
    -0.4012095f,
    -1.2403086f,
    1.3341029f,
    -4.0021892f,
    5.5071769f,
    -2.2167544f,
    1.4586378f,
    3.5505357f,
    2.1736257f,
    0.2926931f,
    -1.3599879f,
    -2.4219902f,
    2.4523888f,
    -1.2746986f,
    2.8916476f,
    0.0545256f,
    -0.3756232f,
};

static const std::size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two floating‑point values with appropriate tolerance.
// For NaN and infinities we use std::isnan / std::isinf checks.
static void ExpectFloatEqual(float actual, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        if (expected > 0) {
            EXPECT_TRUE(std::isinf(actual) && actual > 0) << "Expected +INF, got " << actual;
        } else {
            EXPECT_TRUE(std::isinf(actual) && actual < 0) << "Expected -INF, got " << actual;
        }
    } else {
        // Use a relative tolerance of 1e-5 (sufficient for the reference data)
        const float abs_tol = 1e-5f;
        EXPECT_NEAR(actual, expected, abs_tol);
    }
}

// ---------------------------------------------------------------------------
// Test case: run qhmath_cot_f over the static dataset and verify results.
TEST(CotF, ReferenceValues) {
    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float input = test_inputs[i];
        float expected = test_expected_outputs[i];
        float result = qhmath_cot_f(input);
        ExpectFloatEqual(result, expected);
    }
}

// ---------------------------------------------------------------------------
// Entry point for standalone execution (optional – GTest provides its own main if omitted)
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
