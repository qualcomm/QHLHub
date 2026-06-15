#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_cimag_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_cimag_f with:
 *   - Positive cases (valid complex inputs covering sign, zero, infinities, NaNs)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_F1 -> Replaced by a loop inside a TEST case that calls
 *                         qhcomplex_cimag_f for each input and compares the
 *                         result with the expected output.
 *   - Direct array definitions -> Kept as static const arrays.
 *   - Equality checks -> Replaced by EXPECT_* assertions with special handling
 *                         for NaN and signed zero using std::isnan and
 *                         std::signbit.
 */

#include <gtest/gtest.h>
#include <complex>
#include <cmath>
#include <vector>

extern "C" {
#include "qhcomplex.h"
}

// After including qhcomplex.h, neutralize any C complex macros that may clash
#ifdef complex
#undef complex
#endif
#ifdef I
#undef I
#endif
#ifdef _Complex_I
#undef _Complex_I
#endif

// ---------------------------------------------------------------------------
// Test data (mirrors the original C test file)
// ---------------------------------------------------------------------------
static const _Complex float test_inputs[] = {
    {  1.0f,  1.0f },
    {  1.0f, -1.0f },
    { -1.0f,  1.0f },
    { -1.0f, -1.0f },
    {  0.0f,  0.0f },
    {  0.0f, -0.0f },
    { -0.0f,  0.0f },
    { -0.0f, -0.0f },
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
    1.0f ,
   -1.0f,
    1.0f,
   -1.0f,
    0.0f,
   -0.0f,
    0.0f,
   -0.0f,
    INFINITY,
   -INFINITY,
    INFINITY,
   -INFINITY,
    NAN,
   -NAN,
    NAN,
   -NAN
};

static const std::size_t TEST_INPUTS_CNT =
    sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two floating‑point values respecting NaN and signed zero
// ---------------------------------------------------------------------------
static void ExpectFloatEqual(float got, float expected) {
    if (std::isnan(expected)) {
        // Expected NaN (sign may be positive or negative)
        EXPECT_TRUE(std::isnan(got)) << "Result is not NaN as expected";
        // Compare sign bits when both are NaN
        if (std::signbit(expected) != std::signbit(got)) {
            ADD_FAILURE() << "NaN sign mismatch (expected signbit="
                          << std::signbit(expected) << ", got signbit="
                          << std::signbit(got) << ")";
        }
    } else if (expected == 0.0f) {
        // Expected zero (could be +0 or -0)
        EXPECT_EQ(got, 0.0f) << "Result is not zero as expected";
        EXPECT_EQ(std::signbit(got), std::signbit(expected))
            << "Zero sign mismatch (expected signbit="
            << std::signbit(expected) << ", got signbit="
            << std::signbit(got) << ")";
    } else {
        // Normal finite numbers or infinities – direct equality works
        EXPECT_EQ(got, expected);
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhcomplex_cimag_f
// ---------------------------------------------------------------------------
TEST(CImagF, ValidCases) {
    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float result = qhcomplex_cimag_f(test_inputs[i]);
        ExpectFloatEqual(result, test_expected_outputs[i]);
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
