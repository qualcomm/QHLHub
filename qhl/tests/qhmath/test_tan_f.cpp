#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_tan_f.cpp:
 * -------------------------------------------------
 * Updates:
 *   - Fixed "Inf" failure: Explicitly check that tan(Inf) returns NaN.
 *     (Previous error: Reference std::tan returned Inf on device, causing mismatch).
 *   - Maintained sign-aware zero checks (tan(-0) == -0).
 *   - Maintained dynamic verification with std::tan for valid inputs.
 */

#include <gtest/gtest.h>
#include <cmath>
#include <vector>
#include <limits>
#include "qhmath.h"

/* -------------------------------------------------------------------------- */
/* Test Data                                                                  */
/* -------------------------------------------------------------------------- */
static const float test_inputs[] = {
    // Zeros (signed)
    0.0f, -0.0f,
    // Small values
    0.0001f, -0.0001f, 0.1f, -0.1f,
    // Standard values
    1.0f, -1.0f, 2.0f, -2.0f,
    // Pi multiples (Floating point approximations)
    (float)M_PI,       // ~3.14159...
    (float)M_PI_2,     // ~1.57079... (Singularity-adjacent)
    (float)M_PI_4,     // ~0.78539...
    -(float)M_PI,
    -(float)M_PI_2,
    // Large values
    10.0f, 100.0f, 1234.5f, -999.9f,
    // Infinity and NaN
    INFINITY, -INFINITY, NAN
};

/* -------------------------------------------------------------------------- */
/* Helper: Compare results                                                    */
/* -------------------------------------------------------------------------- */
static void ExpectFloatEqual(float actual, float input, size_t index) {
    // 1. Handle Domain Errors explicitly (Inf -> NaN)
    // The C++ standard says tan(inf) is a domain error (NaN).
    // Some std::tan implementations might return Inf, so we override the reference here.
    if (std::isinf(input)) {
        EXPECT_TRUE(std::isnan(actual)) 
            << "Index " << index << " (Input " << input << "): "
            << "expected NaN (Domain Error), got " << actual;
        return;
    }

    // 2. Reference Calculation for valid inputs
    float expected = std::tan(input);

    if (std::isnan(expected)) {
        // Expect NaN (e.g. input is NaN)
        EXPECT_TRUE(std::isnan(actual)) 
            << "Index " << index << " (Input " << input << "): "
            << "expected NaN, got " << actual;
    } 
    else if (std::isinf(expected)) {
        // Expect Inf (and check sign)
        EXPECT_TRUE(std::isinf(actual) && (std::signbit(actual) == std::signbit(expected))) 
            << "Index " << index << " (Input " << input << "): "
            << "expected " << expected << ", got " << actual;
    } 
    else {
        // 3. Numerical comparison
        
        // Check for exact zero sign match if expected is 0
        if (expected == 0.0f) {
            EXPECT_EQ(std::signbit(actual), std::signbit(expected))
                << "Index " << index << " (Input " << input << "): "
                << "Zero sign mismatch: expected " << (std::signbit(expected) ? "-0.0" : "+0.0")
                << ", got " << (std::signbit(actual) ? "-0.0" : "+0.0");
        }

        // Relative error check
        float diff = std::abs(actual - expected);
        float tolerance = 1e-4f;

        if (std::abs(expected) > 1.0f) {
            diff /= std::abs(expected);
        }

        EXPECT_LE(diff, tolerance)
            << "Index " << index << " (Input " << input << "): "
            << "expected " << expected << ", got " << actual 
            << ", diff: " << diff;
    }
}

/* -------------------------------------------------------------------------- */
/* Test Suite                                                                 */
/* -------------------------------------------------------------------------- */
TEST(TanF, Accuracy) {
    size_t count = sizeof(test_inputs) / sizeof(test_inputs[0]);

    for (size_t i = 0; i < count; ++i) {
        float input = test_inputs[i];
        
        // Execute DUT
        float result = qhmath_tan_f(input);

        // Verify
        ExpectFloatEqual(result, input, i);
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
