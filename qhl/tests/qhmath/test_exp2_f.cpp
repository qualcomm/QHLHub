#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_exp2_f.c:
 * ------------------------------------------------
 * Original logic tested qhmath_exp2_f with:
 *   - Invalid inputs (none for scalar function)
 *   - Positive cases (valid float inputs)
 *   - Typical flow (range of values, including special IEEE values)
 *   - Boundary checks (0, infinities, NaN, fractional exponents)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a loop inside a TEST case that calls
 *                     qhmath_exp2_f for each input and compares against
 *                     the reference array.
 *   - Reference array generation -> Kept as static const array.
 *   - Special value handling (NaN, INF) -> Replaced by explicit
 *                     std::isnan / std::isinf checks.
 *   - Tolerance handling -> EXPECT_NEAR used for non‑exact values,
 *                     EXPECT_FLOAT_EQ for exact powers of two.
 */

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <gtest/gtest.h>
#include "qhmath.h"

// ---------------------------------------------------------------------------
// Test data (mirrors the original C test file)
static const float test_inputs[] = {
    -0.0f,
    +0.0f,
    -INFINITY,
    INFINITY,
    NAN,
    1.0f,
    2.0f,
    3.0f,
    4.0f,
    5.0f,
    6.0f,
    7.0f,
    8.0f,
    9.0f,
    10.0f,
    0.5f,
    0.25f,
    0.1f,
    -0.1f,
    -0.5f,
};

static const float test_expected_outputs[] = {
    1.0f,
    1.0f,
    0.0f,
    INFINITY,
    NAN,
    2.0f,
    4.0f,
    8.0f,
    16.0f,
    32.0f,
    64.0f,
    128.0f,
    256.0f,
    512.0f,
    1024.0f,
    static_cast<float>(M_SQRT2),                     // 2^(0.5)
    static_cast<float>(1.1892071150027210667f),      // 2^(0.25)
    static_cast<float>(1.0717734625362931642f),      // 2^(0.1)
    static_cast<float>(0.93303299153680741598f),     // 2^(-0.1)
    static_cast<float>(M_SQRT1_2),                   // 2^(-0.5)
};

static constexpr size_t TEST_COUNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare a single result with the expected value
static void CompareResult(float result, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(result)) << "Expected NaN, got " << result;
    } else if (std::isinf(expected)) {
        EXPECT_TRUE(std::isinf(result) && (result > 0) == (expected > 0))
            << "Expected " << (expected > 0 ? "INF" : "-INF")
            << ", got " << result;
    } else {
        // For exact powers of two and simple fractions we can use FLOAT_EQ.
        // For the two non‑integer exponents we allow a small absolute tolerance.
        if (std::fabs(expected - 1.0f) < 1e-6f ||               // 1.0
            std::fabs(expected - 2.0f) < 1e-6f ||               // 2.0
            std::fabs(expected - 4.0f) < 1e-6f ||               // 4.0
            std::fabs(expected - 8.0f) < 1e-6f ||               // 8.0
            std::fabs(expected - 16.0f) < 1e-6f ||              // 16.0
            std::fabs(expected - 32.0f) < 1e-6f ||              // 32.0
            std::fabs(expected - 64.0f) < 1e-6f ||              // 64.0
            std::fabs(expected - 128.0f) < 1e-6f ||             // 128.0
            std::fabs(expected - 256.0f) < 1e-6f ||             // 256.0
            std::fabs(expected - 512.0f) < 1e-6f ||             // 512.0
            std::fabs(expected - 1024.0f) < 1e-6f) {            // 1024.0
            EXPECT_FLOAT_EQ(result, expected);
        } else {
            // Use a modest absolute tolerance for the fractional exponents.
            const float tol = 1e-5f;
            EXPECT_NEAR(result, expected, tol);
        }
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhmath_exp2_f
TEST(QhmathExp2F, ValidInputs) {
    for (size_t i = 0; i < TEST_COUNT; ++i) {
        float input  = test_inputs[i];
        float expect = test_expected_outputs[i];
        float result = qhmath_exp2_f(input);
        CompareResult(result, expect);
    }
}

// ---------------------------------------------------------------------------
// Entry point for standalone execution
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
