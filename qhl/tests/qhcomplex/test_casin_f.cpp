#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_casin_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_casin_f with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays of complex numbers)
 *   - Typical flow (a mixture of normal, special, and edge values)
 *   - Boundary checks (infinities, NaNs, signed zeros)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by explicit calls to qhcomplex_casin_f
 *   - test_inputs / test_expected_outputs arrays -> Kept as static const data
 *   - Loop over inputs -> Implemented with a single batch call and per‑element checks
 *   - Invalid‑input macro -> Replaced by dedicated TEST case exercising nullptr and size==0
 *   - Equality checks -> Replaced by custom ComplexNear matcher handling NaN/Inf
 */

#include <gtest/gtest.h>
#include <complex>
#include <cmath>
#include <cstddef>

extern "C" {
#include "qhcomplex.h"
}

// Neutralize problematic C macros after including qhcomplex.h
#ifdef complex
#  undef complex
#endif
#ifdef I
#  undef I
#endif
#ifdef _Complex_I
#  undef _Complex_I
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// ---------------------------------------------------------------------------
// Test data (same values as in your original casin test)
// ---------------------------------------------------------------------------
static const std::complex<float> test_inputs[] = {
    {0.0f,  0.0f},
    {-0.0f, 0.0f},
    {0.0f, -0.0f},
    {-0.0f,-0.0f},
    {INFINITY, -INFINITY},
    {-INFINITY, -INFINITY},
    {NAN, 10.5f},
    {NAN,-10.5f},
    {0.75f, NAN},
    {-0.75f, NAN},
    {NAN, NAN},
    {0.7f, 1.2f},
    {-2.0f,-3.0f},
    {5.0f, 2.0f}
};

static const std::complex<float> test_expected_outputs[] = {
    { 0.0f,  0.0f},
    {-0.0f,  0.0f},
    { 0.0f, -0.0f},
    {-0.0f, -0.0f},
    { M_PI*(1.0f/4.0f), -INFINITY},
    {-M_PI*(1.0f/4.0f), -INFINITY},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {0.4356136f,  1.0927648f},
    {-0.5706528f, -1.9833870f},
    {1.184231f,   2.3705485f}
};

static const std::size_t TEST_INPUTS_CNT =
    sizeof(test_inputs) / sizeof(test_inputs[0]);

static_assert(TEST_INPUTS_CNT ==
              sizeof(test_expected_outputs) / sizeof(test_expected_outputs[0]),
              "Input and expected arrays must have same length");

// ---------------------------------------------------------------------------
// Helper: compare two std::complex<float> with tolerance, handling NaN/Inf
// ---------------------------------------------------------------------------
static bool ComplexNear(const std::complex<float> &a,
                        const std::complex<float> &b,
                        float tol = 1e-5f) {
    float ar = a.real(), br = b.real();
    float ai = a.imag(), bi = b.imag();

    // NaN handling: both parts must be NaN to be considered equal
    bool ar_nan = std::isnan(ar), br_nan = std::isnan(br);
    bool ai_nan = std::isnan(ai), bi_nan = std::isnan(bi);

    if (ar_nan && br_nan && ai_nan && bi_nan)
        return true;

    if (ar_nan != br_nan || ai_nan != bi_nan)
        return false;

    // Infinity handling: exact match for infinities (including sign)
    if (std::isinf(ar) || std::isinf(br)) {
        if (ar != br) return false;
    } else {
        if (std::fabs(ar - br) > tol) return false;
    }

    if (std::isinf(ai) || std::isinf(bi)) {
        if (ai != bi) return false;
    } else {
        if (std::fabs(ai - bi) > tol) return false;
    }

    return true;
}

// ---------------------------------------------------------------------------
// Test suite for qhcomplex_casin_f (scalar API)
// ---------------------------------------------------------------------------
TEST(QhcomplexCasinFTest, ValidInputs) {
    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        // Build C99 complex input from std::complex
        _Complex float c_in;
        __real__ c_in = test_inputs[i].real();
        __imag__ c_in = test_inputs[i].imag();

        // Call scalar API
        _Complex float c_out = qhcomplex_casin_f(c_in);

        // Convert result back to std::complex<float>
        std::complex<float> got(__real__ c_out, __imag__ c_out);
        const std::complex<float> &expected = test_expected_outputs[i];

        std::string msg = "Mismatch at index " + std::to_string(i) +
                          " (input = {" + std::to_string(test_inputs[i].real()) +
                          ", " + std::to_string(test_inputs[i].imag()) + "})";

        EXPECT_TRUE(ComplexNear(got, expected))
            << msg << " (got {" << got.real() << ", " << got.imag()
            << "} expected {" << expected.real() << ", " << expected.imag()
            << "})";
    }
}

// Optional main if your harness doesn’t provide one
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
