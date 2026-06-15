#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_csin_f.c:
 * -------------------------------------------------
 * Original logic tested qhcomplex_csin_f with:
 *   - Positive cases (valid complex numbers)
 *   - Special cases (NaN, infinities, signed zeros)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by a GTest TEST case that iterates
 *                           over the input/expected arrays.
 *   - Direct array initializers remain, but use std::complex<float>.
 *   - Comparison logic is expressed with EXPECT_TRUE(isnan/inf) and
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


// ---------------------------------------------------------------------------
// Test data (mirrors the original C arrays)
// ---------------------------------------------------------------------------
static const std::complex<float> test_inputs[] = {
    {-2.0f, -3.0f},
    { 0.7f,  1.2f},
    { NAN,   NAN},
    { INFINITY, NAN},
    {-INFINITY, NAN},
    {10.0f,  NAN},
    { NAN, -10.0f},
    { 0.0f,  NAN},
    {-0.0f,  NAN},
    { NAN,  9.0f},
    { NAN, -9.0f},
    { NAN,  INFINITY},
    { NAN, -INFINITY},
    { NAN,  0.0f},
    { NAN, -0.0f},
    { INFINITY,  6.75f},
    { INFINITY, -6.75f},
    {-INFINITY,  6.75f},
    {-INFINITY, -6.75f},
    { 4.625f,  INFINITY},
    { 4.625f, -INFINITY},
    {-4.625f,  INFINITY},
    {-4.625f, -INFINITY},
    { INFINITY,  INFINITY},
    {-INFINITY,  INFINITY},
    { INFINITY, -INFINITY},
    {-INFINITY, -INFINITY},
    { INFINITY,  0.0f},
    {-INFINITY, -0.0f},
    {-INFINITY,  0.0f},
    {-INFINITY, -0.0f},
    { 0.0f, INFINITY},
    {-0.0f, INFINITY},
    { 0.0f,-INFINITY},
    {-0.0f,-INFINITY},
    { 0.0f, 0.0f},
    {-0.0f, 0.0f},
    { 0.0f,-0.0f},
    {-0.0f,-0.0f}
};

static const std::complex<float> test_expected_outputs[] = {
    {-9.1544991f,   4.1689069f},
    { 1.16645634f,  1.1544998f},
    { NAN, NAN},
    { NAN, NAN},
    { NAN, NAN},
    { NAN, NAN},
    { NAN, NAN},
    { 0.0f, NAN},
    {-0.0f, NAN},
    { NAN, NAN},
    { NAN, NAN},
    { NAN, -INFINITY},
    { NAN, -INFINITY},
    { NAN,  0.0f},
    { NAN,  0.0f},
    { NAN, NAN},
    { NAN, NAN},
    { NAN, NAN},
    { NAN, NAN},
    {-INFINITY, -INFINITY},
    {-INFINITY,  INFINITY},
    { INFINITY, -INFINITY},
    { INFINITY,  INFINITY},
    { NAN, -INFINITY},
    { NAN, -INFINITY},
    { NAN, -INFINITY},
    { NAN, -INFINITY},
    { NAN, 0.0f},
    { NAN, 0.0f},
    { NAN, 0.0f},
    { NAN, 0.0f},
    { 0.0f, INFINITY},
    {-0.0f, INFINITY},
    { 0.0f,-INFINITY},
    {-0.0f,-INFINITY},
    { 0.0f, 0.0f},
    {-0.0f, 0.0f},
    { 0.0f,-0.0f},
    {-0.0f,-0.0f}
};

static const size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two float values respecting NaN/Inf semantics
// ---------------------------------------------------------------------------
static void ExpectFloatEqual(float actual, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << ": expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        EXPECT_TRUE(std::isinf(actual)) << ": expected Inf, got " << actual;
        // sign check
        EXPECT_EQ(std::signbit(expected), std::signbit(actual))
            << ": sign mismatch (expected " << (std::signbit(expected) ? "-" : "+")
            << "Inf, got " << (std::signbit(actual) ? "-" : "+") << "Inf)";
    } else {
        // finite values – use a tight tolerance
        const float tol = 1e-5f;
        EXPECT_NEAR(actual, expected, tol) << ": expected " << expected << ", got " << actual;
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhcomplex_csin_f
// ---------------------------------------------------------------------------
TEST(CSinF, Accuracy) {
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        const std::complex<float>& in  = test_inputs[i];
        const std::complex<float>& ref = test_expected_outputs[i];

        // Call the function under test (C API expects C99 complex)
		_Complex float c_in;
        __real__ c_in = in.real();
        __imag__ c_in = in.imag();

		_Complex float ref_in;
        __real__ ref_in = ref.real();
        __imag__ ref_in = ref.imag();
		
        _Complex float c_result = qhcomplex_csin_f(c_in);

		float res_re = __real__ c_result;
		float res_im = __imag__ c_result;
		float ref_re = __real__ ref_in;
		float ref_im = __imag__ ref_in;		
		
        // Compare real and imaginary parts separately
        ExpectFloatEqual(res_re, ref_re);
        ExpectFloatEqual(res_im, ref_im);
    }
}

// ---------------------------------------------------------------------------
// Main entry point for standalone execution
// ---------------------------------------------------------------------------
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
