#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_floor_f.c:
 * ------------------------------------------------
 * Original logic tested qhmath_floor_f with:
 *   - Positive cases (valid input array)
 *   - Boundary checks (INF, -INF, NaN, large magnitude values)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a GTest TEST case that iterates over the
 *                     input array, calls qhmath_floor_f, and checks the
 *                     result against the reference array.
 *   - EXPECT_FLOAT_EQ / special NaN handling -> Implemented with
 *                     EXPECT_FLOAT_EQ for normal numbers and
 *                     EXPECT_TRUE(std::isnan(...)) for NaN values.
 */

#include "qhmath.h"
#include <gtest/gtest.h>
#include <cmath>
#include <cstddef>

// ---------------------------------------------------------------------------
// Test data (identical to the legacy test_floor_f.c)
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
    -513.0000000f,
     512.0000000f,
    -89.0000000f,
     88.0000000f,
    -1.0000000f,
     0.0000000f,
    -9.0000000f,
     4.0000000f,
    -9.0000000f,
    -7.0000000f,
     9.0000000f,
     0.0000000f,
    -1.0000000f,
     0.0000000f,
     0.0000000f,
    -1.0000000f,
     4176827.0000000f,
    -4176828.0000000f
};

static constexpr size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two floats taking NaN into account
static void ExpectFloatEqual(float actual, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else {
        // For normal numbers (including infinities) EXPECT_FLOAT_EQ works fine
        EXPECT_FLOAT_EQ(actual, expected);
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhmath_floor_f
TEST(FloorF, ValidInputs) {
    ASSERT_EQ(TEST_INPUTS_CNT, sizeof(test_expected_outputs) / sizeof(test_expected_outputs[0]))
        << "Input and expected output arrays must have the same length";

    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float inp = test_inputs[i];
        float exp = test_expected_outputs[i];
        float got = qhmath_floor_f(inp);
        ExpectFloatEqual(got, exp);
    }
}

// ---------------------------------------------------------------------------
// Entry point for standalone execution (optional – GTest provides its own main)
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
