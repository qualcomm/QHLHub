#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_atan2_f.c:
 * ----------------------------------------------
 * Original logic tested qhmath_atan2_f with two input arrays (y and x) and expected outputs,
 * using the macro:
 *   TEST_FUN_F2(qhmath_atan2_f, test_inputs1, test_inputs2, TEST_INPUTS_CNT, test_expected_outputs)
 *
 * In this GTest migration, the macro is replaced by an explicit test that:
 *   - Iterates over all pairs (y, x)
 *   - Compares outputs using EXPECT_FLOAT_EQ for finite values
 *   - Uses EXPECT_TRUE(std::isnan(...)) for NaN expectations
 *   - Verifies sign of zeros using std::signbit when expected is ±0.0
 */

#include <gtest/gtest.h>
#include <cmath>
#include "qhmath.h"

namespace {
constexpr float PI  = 3.14159265358979323846f;
constexpr float PI_2 = PI / 2.0f;
constexpr float PI_4 = PI / 4.0f;
}

// y-values
static const float test_inputs1[] = {
    -0x1.0223ap+3,  0x1.161868p+2, -0x1.0c34b4p+3, -0x1.a206fp+2,  0x1.288bbcp+3,
    -0x1.9ccd8cp+2, 0x1.f6f80ep+2, -0x1.95882cp-1,  0x1.3b3d62p-1,
    1.0f,  1.0f, -1.0f, -1.0f, 10.0f,
    0.0f, -0.0f, 0.0f, -0.0f, 0.0f, -0.0f, 0.0f, -0.0f,
    INFINITY, -INFINITY, INFINITY, -INFINITY, INFINITY, -INFINITY,
    -2.0f, -2.0f, 3.0f,  3.0f,  3.0f, -3.0f, 3.0f, -3.0f,
    NAN, NAN, 5.0f, -5.0f, NAN,
};

// x-values
static const float test_inputs2[] = {
    0x1.22484cp+2, -0x1.1c6a6cp+3, -0x1.61bde2p+1,  0x1.24528p+2,  0x1.33eddap+2,
    0x1.52fb12p-1, 0x1.ab3ff8p-5,  0x1.eb4a2ep+2,   0x1.018606p+1,
    1.0f, -1.0f, -1.0f,  1.0f,  20.0f,
   -2.0f, -2.0f, -0.0f, -0.0f,  2.0f,  2.0f, +0.0f, +0.0f,
    3.0f,  3.0f, -INFINITY, -INFINITY, +INFINITY, +INFINITY,
    +0.0f, -0.0f, +0.0f, -0.0f, -INFINITY, -INFINITY, INFINITY, INFINITY,
    5.0f, -5.0f, NAN, NAN, NAN,
};

// expected angles (replace M_PI* macros with numeric expressions)
static const float test_expected_outputs[] = {
    -0x1.0effbap+0,  0x1.57eb78p+1, -0x1.e3a92cp+0, -0x1.ebccccp-1,
     0x1.178792p+0, -0x1.77f02cp+0,  0x1.906cccp+0, -0x1.a52304p-4,  0x1.301b76p-2,
    0.7853982f,  2.3561945f, -2.3561945f, -0.7853982f,
    0.4636476f,
    PI,  -PI,  PI,  -PI,
    0.0f, -0.0f,  0.0f, -0.0f,
    PI_2, -PI_2,
    3.0f*PI/4.0f,  -3.0f*PI/4.0f,
    PI_4, -PI_4,
    -PI_2, -PI_2,  PI_2,  PI_2,
    PI, -PI,
    0.0f, -0.0f,
    NAN, NAN, NAN, NAN, NAN,
};

static const size_t TEST_INPUTS_CNT = sizeof(test_inputs1) / sizeof(test_inputs1[0]);

TEST(ATan2FTest, AllPairs) {
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float y = test_inputs1[i];
        float x = test_inputs2[i];
        float result = qhmath_atan2_f(y, x);
        float expected = test_expected_outputs[i];
        if (std::isnan(expected)) {
            EXPECT_TRUE(std::isnan(result)) << "Index " << i << " expected NaN";
        } else {
            EXPECT_FLOAT_EQ(result, expected) << "Index " << i;
            if (expected == 0.0f) {
                EXPECT_EQ(std::signbit(result), std::signbit(expected))
                    << "Index " << i << " expected sign of zero to match";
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
