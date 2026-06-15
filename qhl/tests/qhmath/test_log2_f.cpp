#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_log2_f.c:
 * ------------------------------------------------
 * Original logic tested qhmath_log2_f with:
 *   - Invalid inputs (N/A for scalar float function)
 *   - Positive cases (valid float inputs)
 *   - Typical flow (range of values including special IEEE floats)
 *   - Boundary checks ( infinities, NaN, zero, large numbers )
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a loop inside a TEST case that calls
 *                     qhmath_log2_f for each input and checks the result.
 *   - Expected output comparison -> Replaced by EXPECT_NEAR for normal
 *                     numbers and EXPECT_TRUE(std::isnan/ std::isinf) for
 *                     special cases.
 *   - Test input/expected arrays -> Kept as static const arrays.
 */

#include "qhmath.h"
#include <gtest/gtest.h>
#include <cmath>
#include <cstddef>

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
    static_cast<float>(M_LOG2E),
    3.3219280948873623f,
    13.287712379549449f,
};

static const size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// Tolerance for comparing normal floating‑point results
static const float kTolerance = 1e-5f;

TEST(Log2F, KnownValues) {
    ASSERT_EQ(TEST_INPUTS_CNT, sizeof(test_expected_outputs) / sizeof(test_expected_outputs[0]))
        << "Input and expected output arrays must have the same length";

    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float input  = test_inputs[i];
        float expect = test_expected_outputs[i];
        float result = qhmath_log2_f(input);

        if (std::isnan(expect)) {
            EXPECT_TRUE(std::isnan(result))
                << "Input[" << i << "] = " << input << " expected NaN but got " << result;
        } else if (std::isinf(expect)) {
            EXPECT_TRUE(std::isinf(result) && (std::signbit(expect) == std::signbit(result)))
                << "Input[" << i << "] = " << input << " expected "
                << (std::signbit(expect) ? "-inf" : "+inf")
                << " but got " << result;
        } else {
            EXPECT_NEAR(result, expect, kTolerance)
                << "Input[" << i << "] = " << input << " expected " << expect
                << " but got " << result;
        }
    }
}

// Stand‑alone test runner entry point
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
