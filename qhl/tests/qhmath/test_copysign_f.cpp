#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_copysign_f.c:
 * -------------------------------------------------
 * Original logic tested qhmath_copysign_f with a list of input pairs (x, y)
 * and expected outputs via:
 *   TEST_FUN_F2(qhmath_copysign_f, test_inputs1, test_inputs2, TEST_INPUTS_CNT, test_expected_outputs)
 *
 * In this GTest migration, the macro is replaced by an explicit loop that:
 *   - Iterates through all pairs
 *   - Compares using EXPECT_FLOAT_EQ for finite values
 *   - Uses EXPECT_TRUE(std::isnan(...)) for NaN expectations
 *   - Verifies sign of zeros and infinities via std::signbit when applicable
 */

#include <gtest/gtest.h>
#include <cmath>
#include "qhmath.h"

static const float test_inputs1[] = { // x
    1.0f, 1.0f, INFINITY, NAN, 5.0f, 5.0f
};
static const float test_inputs2[] = { // y
    2.0f, -2.0f, -2.0f, -2.0f, 0.0f, -0.0f
};
static const float test_expected_outputs[] = {
    1.0f, -1.0f, -INFINITY, NAN, 5.0f, -5.0f
};
static const size_t TEST_INPUTS_CNT = sizeof(test_inputs1) / sizeof(test_inputs1[0]);

TEST(CopysignFTest, AllPairs) {
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float x = test_inputs1[i];
        float y = test_inputs2[i];
        float result = qhmath_copysign_f(x, y);
        float expected = test_expected_outputs[i];
        if (std::isnan(expected)) {
            EXPECT_TRUE(std::isnan(result)) << "Index " << i << " expected NaN";
        } else {
            EXPECT_FLOAT_EQ(result, expected) << "Index " << i;
            // For zeros and infinities, also check sign
            if (expected == 0.0f || std::isinf(expected)) {
                EXPECT_EQ(std::signbit(result), std::signbit(expected)) << "Index " << i << " sign mismatch";
            }
        }
    }
}

// Note: Remove this main() if you link against gtest_main to avoid duplicate symbol errors.
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
