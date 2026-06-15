#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_creal_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_creal_f with:
 *   - Positive cases (valid complex inputs covering sign, zero, infinities, NaNs)
 *   - Boundary checks (edge values like +/-0.0, INFINITY, NAN)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_F1 -> Replaced by a TEST case that iterates over the
 *                         input array, calls qhcomplex_creal_f, and checks
 *                         the result against the expected array.
 *   - Direct array definitions remain; they are declared as static const.
 *   - EXPECT_FLOAT_EQ is used for normal floating‑point comparisons.
 *   - For NaN results, std::isnan is used because NaN != NaN.
 */

#include <gtest/gtest.h>
#include <complex>
#include <cmath>
#include <cstddef>
extern "C" {
#include "qhcomplex.h"
}
// Neutralize C macros before using std::complex in this TU
#ifdef complex
  #undef complex
#endif
#ifdef I
  #undef I
#endif
#ifdef _Complex_I
  #undef _Complex_I
#endif

#include <complex>

// Test data – identical to the legacy C test
static const _Complex float test_inputs[] = {
    {  1.0f,       1.0f },
    {  1.0f,      -1.0f },
    { -1.0f,       1.0f },
    { -1.0f,      -1.0f },
    {  0.0f,       0.0f },
    {  0.0f,      -0.0f },
    { -0.0f,       0.0f },
    { -0.0f,      -0.0f },
    {  INFINITY,  INFINITY },
    {  INFINITY, -INFINITY },
    { -INFINITY,  INFINITY },
    { -INFINITY, -INFINITY },
    {  NAN,       NAN },
    {  NAN,      -NAN },
    { -NAN,       NAN },
    { -NAN,      -NAN }
};

static const float test_expected_outputs[] = {
    1.0f,
    1.0f,
    -1.0f,
    -1.0f,
    0.0f,
    0.0f,
    -0.0f,
    -0.0f,
    INFINITY,
    INFINITY,
    -INFINITY,
    -INFINITY,
    NAN,
    NAN,
    -NAN,
    -NAN
};

static const size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// Helper to compare two floats, handling NaN correctly
static void ExpectFloatEqual(float actual, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        // Preserve sign of infinity
        if (std::signbit(expected))
            EXPECT_TRUE(std::signbit(actual) && std::isinf(actual))
                << "Expected -inf, got " << actual;
        else
            EXPECT_TRUE(!std::signbit(actual) && std::isinf(actual))
                << "Expected +inf, got " << actual;
    } else {
        EXPECT_FLOAT_EQ(actual, expected);
    }
}

// Test suite for qhcomplex_creal_f
TEST(CrealF, ValidInputs) {
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float result = qhcomplex_creal_f(test_inputs[i]);
        ExpectFloatEqual(result, test_expected_outputs[i]);
    }
}

// Entry point for standalone execution (optional – GTest discovers tests automatically)
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
