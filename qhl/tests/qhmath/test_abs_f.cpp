#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_abs_f.c:
 * -------------------------------------------------
 * Original logic tested qhmath_abs_f with:
 *   - Positive cases (valid float inputs)
 *   - Typical flow (a mix of positive, negative, zero, large values)
 *   - Boundary checks (INFINITY, -INFINITY, NAN)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a loop inside a TEST case that calls
 *                     qhmath_abs_f for each input and uses EXPECT_* checks.
 *   - test_inputs / test_expected_outputs arrays -> Kept as static const data.
 *   - NaN comparison -> Handled with std::isnan() and EXPECT_TRUE.
 */

#include <cmath>
#include <cstddef>
#include "qhmath.h"
#include "gtest/gtest.h"

static const float test_inputs[] = {
    -0.0f,
    0.0f,
    0.1f,
    -0.01f,
    0.7f,
    -0.7f,
    0.785398163397f, // pi/4
    -0.0001f,
    -190000.0f,
    2000000.0f,
    INFINITY,
    -INFINITY,
    NAN
};

static const float test_expected_outputs[] = {
    0.0f,
    0.0f,
    0.1f,
    0.01f,
    0.7f,
    0.7f,
    0.785398163397f, // pi/4
    0.0001f,
    190000.0f,
    2000000.0f,
    INFINITY,
    INFINITY,
    NAN
};

static const size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

TEST(QhmathAbsF, ValidValues) {
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float input  = test_inputs[i];
        float expect = test_expected_outputs[i];
        float result = qhmath_abs_f(input);

        if (std::isnan(expect)) {
            // NaN must compare using isnan, as NaN != NaN
            EXPECT_TRUE(std::isnan(result)) << "Input index " << i << " (value " << input << ")";
        } else if (std::isinf(expect)) {
            // Infinity comparison – sign is ignored because abs should be +inf
            EXPECT_TRUE(std::isinf(result) && result > 0)
                << "Input index " << i << " (value " << input << ")";
        } else {
            // Regular finite numbers – exact comparison is fine for the test data
            EXPECT_FLOAT_EQ(result, expect)
                << "Input index " << i << " (value " << input << ")";
        }
    }
}

// Entry point for standalone execution
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
