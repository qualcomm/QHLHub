#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_log_f.c:
 * -------------------------------------------------
 * Original logic tested qhmath_log_f with:
 *   - Invalid inputs (NULL pointers, zero size)   // not applicable for scalar log
 *   - Positive cases (valid inputs)               // covered by the input array
 *   - Typical flow (random ranges/equivalence)    // covered by diverse set of values
 *   - Boundary checks (inf, -inf, NaN, large numbers)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a loop inside a TEST case that calls
 *                    qhmath_log_f for each input and checks the result.
 *   - Expected output comparison -> Replaced by EXPECT_TRUE / EXPECT_NEAR
 *                                    depending on whether the expected value
 *                                    is NaN, infinity or a finite number.
 */

#include <cmath>
#include <cstddef>
#include <cstdint>
#include "qhmath.h"
#include "gtest/gtest.h"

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
};

static const float test_expected_outputs[] = {
    NAN,
    -INFINITY,
    -INFINITY,
    0.0f,
    NAN,
    +INFINITY,
    NAN,
    1.0f,
    2.3025850929940457f,
    9.2103403719761827f,
};

static const std::size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// Helper to compare two floating‑point values according to the expected semantics.
static void ExpectFloatEqual(float actual, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        // Preserve sign of infinity
        EXPECT_TRUE(std::isinf(actual) && std::signbit(actual) == std::signbit(expected))
            << "Expected " << (std::signbit(expected) ? "-inf" : "+inf")
            << ", got " << actual;
    } else {
        // Use a relative tolerance suitable for the magnitude of the expected value.
        const float abs_tol = 1e-5f;
        EXPECT_NEAR(actual, expected, abs_tol)
            << "Expected " << expected << ", got " << actual;
    }
}

// Test suite for qhmath_log_f accuracy
TEST(QhmathLogF, Accuracy) {
    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float input  = test_inputs[i];
        float expect = test_expected_outputs[i];
        float result = qhmath_log_f(input);
        ExpectFloatEqual(result, expect);
    }
}

// Entry point for standalone execution (optional – GTest provides its own main if omitted)
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
