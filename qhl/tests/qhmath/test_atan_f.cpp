#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_atan_f.c:
 * ------------------------------------------------
 * Original logic tested qhmath_atan_f with:
 *   - Positive cases (valid scalar inputs)
 *   - Typical flow (range of values including special numbers)
 *   - Boundary checks ( infinities, NaN, zero )
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a loop inside a TEST case that calls
 *                    qhmath_atan_f for each input and compares against
 *                    the reference output using EXPECT_NEAR / EXPECT_TRUE.
 *   - Test data arrays -> Kept as static const arrays.
 *   - No invalid-pointer tests needed (function takes a float, not a pointer).
 */

#include "qhmath.h"
#include "gtest/gtest.h"
#include <cmath>
#include <cstddef>
#include <cstdint>

// ---------------------------------------------------------------------------
// Test data (mirrors the original test_atan_f.c arrays)
// ---------------------------------------------------------------------------
static const float test_inputs[] = {
    -0.0f,
    +0.0f,
    -INFINITY,
    +INFINITY,
    NAN,
    1.5f,
    -1.5f,
    150.0f,
    -150.0f,
    0.5f,
    -0.5f,
    0.25f,
    -0.25f,
    1.0f,
    -1.0f,
};

static const float test_expected_outputs[] = {
    -0.0f,
    +0.0f,
    -M_PI_2,
    M_PI_2,
    NAN,
    0.982793723247329067985710611014666014496877453631628556761f,
    -0.982793723247329067985710611014666014496877453631628556761f,
    1.564129758891028390082177704138146011476364458463650826792f,
    -1.564129758891028390082177704138146011476364458463650826792f,
    0.463647609000806116214256231461214402028537054286120263810f,
    -0.463647609000806116214256231461214402028537054286120263810f,
    0.24497866312686415417208248121127581091414409838118406712f,
    -0.24497866312686415417208248121127581091414409838118406712f,
    M_PI_4,
    -M_PI_4,
};

static const std::size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two floating‑point values respecting NaN semantics
// ---------------------------------------------------------------------------
static void ExpectFloatEqual(float actual, float expected, float tol = 1e-6f) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else if (std::signbit(expected) != std::signbit(actual) && expected == 0.0f) {
        // Preserve sign of zero
        EXPECT_EQ(std::signbit(actual), std::signbit(expected))
            << "Sign of zero differs: expected " << (expected < 0 ? "-0" : "+0")
            << ", got " << (actual < 0 ? "-0" : "+0");
    } else {
        EXPECT_NEAR(actual, expected, tol);
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhmath_atan_f
// ---------------------------------------------------------------------------
TEST(AtanF, ValidValues) {
    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float inp = test_inputs[i];
        float expected = test_expected_outputs[i];
        float result = qhmath_atan_f(inp);
        ExpectFloatEqual(result, expected);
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
