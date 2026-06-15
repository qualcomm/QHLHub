#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_ctan_f.c:
 * -------------------------------------------------
 * Original logic tested qhcomplex_ctan_f with:
 *   - Invalid inputs (NULL pointers, zero size)   <-- not present in this file
 *   - Positive cases (valid complex inputs)
 *   - Typical flow (a wide range of values, including special values)
 *   - Boundary checks (NaN, infinities, signed zeros)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by an explicit loop over the
 *                           test_inputs array with per‑element EXPECT checks.
 *   - Reference generation -> The expected outputs are already provided
 *                             in test_expected_outputs[].
 *   - NaN/Inf handling -> Handled via std::isnan and std::isinf checks.
 *   - Loops over sizes -> Single loop over the static array size.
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
// Test data (copied verbatim from the legacy test file)
// ---------------------------------------------------------------------------
static const  _Complex float test_inputs[] = {
    { 0.0f, 0.0f },
    { 0.0f, -0.0f },
    { -0.0f, 0.0f },
    { -0.0f, -0.0f },
    { INFINITY, -0.0f },
    { INFINITY, -2.0f },
    { NAN, -0.0f },
    { NAN, -5.0f },
    { 0.0f, -INFINITY },
    { -0.0f, -INFINITY },
    { INFINITY, -INFINITY },
    { -INFINITY, -INFINITY },
    { NAN, -INFINITY },
    { NAN, INFINITY },
    { 0.0f, NAN },
    { -0.0f, NAN },
    { 0.5f, NAN },
    { -4.5f, NAN },
    { NAN, NAN },
    { 0.7f, 1.2f },
    { -2.0f, -3.0f },
    { 0.001f, 2.0f },
    { 10.0f, 2.0f },
    { 95.0f, 2.0f },
    { 300.0f, 2.0f },
    { 80.0f, 80.0f },
    { -80.0f, -80.0f },
    { 120.0f, 200.0f },
    { -120.0f, -200.0f }
};

static const _Complex float test_expected_outputs[] = {
    { 0.0000000f, 0.0000000f },
    { 0.0000000f, -0.0000000f },
    { -0.0000000f,  0.0000000f },
    { -0.0000000f, -0.0000000f },
    { NAN, -0.0000000f },
    { NAN, NAN },
    { NAN, -0.0000000f },
    { NAN, NAN },
    { 0.0000000f, -1.0000000f },
    { -0.0000000f, -1.0000000f },
    { 0.0000000f, -1.0000000f },
    { -0.0000000f, -1.0000000f },
    { -0.0000000f, -1.0000000f },
    { -0.0000000f, 1.0000000f },
    { 0.0000000f, NAN },
    { -0.0000000f, NAN },
    { NAN, NAN },
    { NAN, NAN },
    { NAN, NAN },
    { 0.17207342386245727539f,  0.95448070764541625976f },
    { 0.00376402540132403373f, -1.00323855876922607421f },
    { 0.00007065079262247309f, 0.96402764320373535156f },
    { 0.03293891251087188721f, 0.98461574316024780273f },
    { 0.03644990175962448120f, 0.99690878391265869140f },
    { 0.00167935306672006845f, 1.03727626800537109375f },
    { 0.0000000f, 1.0000000f },
    { -0.0000000f, -1.0000000f },
    { 0.0000000f, 1.0000000f },
    { -0.0000000f, -1.0000000f }
};

static const size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two float values respecting NaN/Inf semantics
// ---------------------------------------------------------------------------
static void ExpectFloatEqual(float actual, float expected, float tol = 1e-5f) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        EXPECT_TRUE(std::isinf(actual) && (std::signbit(actual) == std::signbit(expected)))
            << "Expected " << (std::signbit(expected) ? "-Inf" : "+Inf")
            << ", got " << actual;
    } else {
        EXPECT_NEAR(actual, expected, tol);
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhcomplex_ctan_f
// ---------------------------------------------------------------------------
TEST(QhcomplexCtanF, Accuracy) {
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        _Complex float in  = test_inputs[i];
		_Complex float got = qhcomplex_ctan_f(in);
		_Complex float exp = test_expected_outputs[i];

		float got_re = __real__ got;
		float got_im = __imag__ got;
		float exp_re = __real__ exp;
		float exp_im = __imag__ exp;

		// Compare real part
		ExpectFloatEqual(got_re, exp_re);

		// Compare imaginary part
		ExpectFloatEqual(got_im, exp_im);
    }
}

// ---------------------------------------------------------------------------
// Main entry point for the test binary (optional – gtest provides its own)
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
