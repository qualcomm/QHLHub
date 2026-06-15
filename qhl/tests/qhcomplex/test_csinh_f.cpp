#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_csinh_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_csinh_f with:
 *   - Positive cases (valid complex inputs)
 *   - Typical flow (various combinations of NaN, infinities, zeros)
 *   - Boundary checks (sign of zero, infinities)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by a GTest TEST case that iterates
 *                           over the input/expected arrays.
 *   - C complex literals -> Replaced by std::complex<float> literals.
 *   - Float comparisons -> Replaced by EXPECT_TRUE(isnan/isinfinite) or
 *                           EXPECT_NEAR for finite values.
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

// Helper to compare two float components respecting NaN/Inf semantics.
static void ExpectFloatEqual(float got, float expected, float tol = 1e-5f) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(got)) << "Expected NaN, got " << got;
    } else if (std::isinf(expected)) {
        EXPECT_TRUE(std::isinf(got)) << "Expected Inf, got " << got;
        // sign check
        EXPECT_EQ(std::signbit(got), std::signbit(expected))
            << "Infinity sign mismatch";
    } else {
        EXPECT_NEAR(got, expected, tol);
    }
}

// Helper to compare two complex numbers component‑wise.
static void ExpectComplexEqual(const _Complex float& got,
                               const _Complex float& expected,
                               float tol = 1e-5f) {
	float got_re = __real__ got;
	float got_im = __imag__ got;
	float expected_re = __real__ expected;
	float expected_im = __imag__ expected;	
    ExpectFloatEqual(got_re, expected_re, tol);
    ExpectFloatEqual(got_im, expected_im, tol);
}

// Test data – reproduced from the legacy C file.
static const _Complex float test_inputs[] = {
    { -2.0f, -3.0f },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::infinity() },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::infinity() },
    { std::numeric_limits<float>::quiet_NaN(), 10.0f },
    { std::numeric_limits<float>::quiet_NaN(), 10.0f },
    { std::numeric_limits<float>::quiet_NaN(), 0.0f },
    { std::numeric_limits<float>::quiet_NaN(),
      -0.0f },
    { 9.0f, std::numeric_limits<float>::quiet_NaN() },
    { -9.0f, std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::infinity(),
      std::numeric_limits<float>::quiet_NaN() },
    { -std::numeric_limits<float>::infinity(),
      std::numeric_limits<float>::quiet_NaN() },
    { 0.0f, std::numeric_limits<float>::quiet_NaN() },
    { -0.0f, std::numeric_limits<float>::quiet_NaN() },
    { 6.75f, std::numeric_limits<float>::infinity() },
    { -6.75f, std::numeric_limits<float>::infinity() },
    { 6.75f, -std::numeric_limits<float>::infinity() },
    { -6.75f, -std::numeric_limits<float>::infinity() },
    { std::numeric_limits<float>::infinity(), 4.625f },
    { -std::numeric_limits<float>::infinity(), 4.625f },
    { std::numeric_limits<float>::infinity(), -4.625f },
    { -std::numeric_limits<float>::infinity(), -4.625f },
    { std::numeric_limits<float>::infinity(),
      std::numeric_limits<float>::infinity() },
    { -std::numeric_limits<float>::infinity(),
      std::numeric_limits<float>::infinity() },
    { std::numeric_limits<float>::infinity(),
      -std::numeric_limits<float>::infinity() },
    { -std::numeric_limits<float>::infinity(),
      -std::numeric_limits<float>::infinity() },
    { std::numeric_limits<float>::infinity(), 0.0f },
    { -std::numeric_limits<float>::infinity(), 0.0f },
    { std::numeric_limits<float>::infinity(), -0.0f },
    { -std::numeric_limits<float>::infinity(), -0.0f },
    { 0.0f, std::numeric_limits<float>::infinity() },
    { -0.0f, std::numeric_limits<float>::infinity() },
    { 0.0f, -std::numeric_limits<float>::infinity() },
    { -0.0f, -std::numeric_limits<float>::infinity() },
    { 0.0f, 0.0f },
    { -0.0f, 0.0f },
    { 0.0f, -0.0f },
    { -0.0f, -0.0f }
};

static const _Complex float test_expected_outputs[] = {
    {  3.5905645f , -0.5309211f },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::quiet_NaN(), 0.0f },
    { std::numeric_limits<float>::quiet_NaN(), -0.0f },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::infinity(),
      std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::infinity(),
      std::numeric_limits<float>::quiet_NaN() },
    { -0.0f, std::numeric_limits<float>::quiet_NaN() },
    { -0.0f, std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::quiet_NaN() },
    { std::numeric_limits<float>::quiet_NaN(),
      std::numeric_limits<float>::quiet_NaN() },
    { -std::numeric_limits<float>::infinity(),
      -std::numeric_limits<float>::infinity() },
    {  std::numeric_limits<float>::infinity(),
      -std::numeric_limits<float>::infinity() },
    { -std::numeric_limits<float>::infinity(),
       std::numeric_limits<float>::infinity() },
    {  std::numeric_limits<float>::infinity(),
       std::numeric_limits<float>::infinity() },
    {  std::numeric_limits<float>::infinity(),
      std::numeric_limits<float>::quiet_NaN() },
    {  std::numeric_limits<float>::infinity(),
      std::numeric_limits<float>::quiet_NaN() },
    {  std::numeric_limits<float>::infinity(),
      std::numeric_limits<float>::quiet_NaN() },
    {  std::numeric_limits<float>::infinity(),
      std::numeric_limits<float>::quiet_NaN() },
    {  std::numeric_limits<float>::infinity(), 0.0f },
    { -std::numeric_limits<float>::infinity(), 0.0f },
    {  std::numeric_limits<float>::infinity(), -0.0f },
    { -std::numeric_limits<float>::infinity(), -0.0f },
    { -0.0f, std::numeric_limits<float>::quiet_NaN() },
    { -0.0f, std::numeric_limits<float>::quiet_NaN() },
    { -0.0f, std::numeric_limits<float>::quiet_NaN() },
    { -0.0f, std::numeric_limits<float>::quiet_NaN() },
    { 0.0f, 0.0f },
    { -0.0f, 0.0f },
    { 0.0f, -0.0f },
    { -0.0f, -0.0f }
};

static constexpr size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Test suite for qhcomplex_csinh_f
// ---------------------------------------------------------------------------
TEST(CsinhF, Accuracy) {
    ASSERT_EQ(TEST_INPUTS_CNT, sizeof(test_expected_outputs) / sizeof(test_expected_outputs[0]))
        << "Input and expected output array sizes differ";

    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        _Complex float got = qhcomplex_csinh_f(test_inputs[i]);
        ExpectComplexEqual(got, test_expected_outputs[i]);
    }
}

// ---------------------------------------------------------------------------
// Main entry point (optional – GTest provides its own main if omitted)
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
