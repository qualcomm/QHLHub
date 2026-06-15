#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_cexp_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_cexp_f with:
 *   - Positive cases (valid complex inputs covering zeros, infinities,
 *     NaNs, and regular numbers)
 *   - Boundary checks (sign of zero, infinities, NaNs)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by a loop inside a TEST case that
 *     calls qhcomplex_cexp_f for each input and compares the result
 *     with the expected output using EXPECT_* assertions.
 *   - C99 float complex -> Replaced by std::complex<float> in C++.
 *   - Direct array size macro -> Replaced by constexpr size_t.
 *   - NaN/Inf checks -> Implemented with std::isnan, std::isinf and
 *     std::signbit helpers.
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

// Helper to compare two std::complex<float> values respecting NaN/Inf semantics.
static void ExpectComplexEqual(const std::complex<float>& expected,
                               const std::complex<float>& actual) {
    // Real part
    if (std::isnan(expected.real())) {
        EXPECT_TRUE(std::isnan(actual.real())) << "Real part expected NaN but got " << actual.real();
    } else if (std::isinf(expected.real())) {
        EXPECT_TRUE(std::isinf(actual.real())) << "Real part expected Inf but got " << actual.real();
        // Preserve sign of infinity
        EXPECT_EQ(std::signbit(expected.real()), std::signbit(actual.real()))
            << "Real part sign mismatch for infinity";
    } else {
        EXPECT_FLOAT_EQ(expected.real(), actual.real()) << "Real part mismatch";
    }

    // Imaginary part
    if (std::isnan(expected.imag())) {
        EXPECT_TRUE(std::isnan(actual.imag())) << "Imag part expected NaN but got " << actual.imag();
    } else if (std::isinf(expected.imag())) {
        EXPECT_TRUE(std::isinf(actual.imag())) << "Imag part expected Inf but got " << actual.imag();
        EXPECT_EQ(std::signbit(expected.imag()), std::signbit(actual.imag()))
            << "Imag part sign mismatch for infinity";
    } else {
        EXPECT_FLOAT_EQ(expected.imag(), actual.imag()) << "Imag part mismatch";
    }
}


// Test data copied from the original C file.
static const std::complex<float> test_inputs[] = {
    {0.0f,0.0f},
    {-0.0f,0.0f},
    {0.0f,-0.0f},
    {-0.0f,-0.0f},
    {INFINITY,0.0f},
    {INFINITY,-0.0f},
    {-INFINITY,0.0f},
    {-INFINITY,-0.0f},
    {0.0f, INFINITY},
    {-0.0f,INFINITY},
    {0.0f, -INFINITY},
    {-0.0f,-INFINITY},
    {100.0f, INFINITY},
    {-100.0f, INFINITY},
    {100.0f, -INFINITY},
    {-100.0f, -INFINITY},
    {-INFINITY,2.0f},
    {-INFINITY,4.0f},
    {INFINITY,2.0f},
    {INFINITY,4.0f},
    {INFINITY,INFINITY},
    {INFINITY,-INFINITY},
    {-INFINITY,INFINITY},
    {-INFINITY,-INFINITY},
    {-INFINITY, NAN},
    {INFINITY, NAN},
    {NAN, 0.0f},
    {NAN, 1.0f},
    {NAN, INFINITY},
    {0.0f, NAN},
    {1.0f, NAN},
    {NAN, NAN},
    {0.7f, 1.2f},
    {-2.0f, -3.0f},
    {5.0f, 2.0f}
};

static const std::complex<float> test_expected_outputs[] = {
    {1.0f, 0.0f},
    {1.0f, 0.0f},
    {1.0f, -0.0f},
    {1.0f, -0.0f},
    {INFINITY,0.0f},
    {INFINITY,-0.0f},
    {0.0f, 0.0f},
    {0.0f, -0.0f},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {-0.0f, 0.0f},
    {-0.0f, -0.0f},
    {-INFINITY,INFINITY},
    {-INFINITY,-INFINITY},
    {INFINITY,NAN},
    {INFINITY,NAN},
    {0.0f, 0.0f},
    {0.0f, -0.0f},
    {0.0f, 0.0f},
    {INFINITY,NAN},
    {NAN, 0.0f},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {0.72969891f, +1.8768962f},
    {-0.1339809f, -0.01909852f},
    {-61.76166666f, 134.951703679f}
};

constexpr size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Test suite for qhcomplex_cexp_f
// ---------------------------------------------------------------------------
TEST(CexpF, Accuracy) {
    static_assert(TEST_INPUTS_CNT == sizeof(test_expected_outputs) / sizeof(test_expected_outputs[0]),
                  "Input and expected output arrays must have the same length");

    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        _Complex float c_in;
        __real__ c_in = test_inputs[i].real();
        __imag__ c_in = test_inputs[i].imag();

        // Call the scalar C API
        _Complex float c_out = qhcomplex_cexp_f(c_in);

        // Convert result back to std::complex<float> for comparison
        std::complex<float> actual(__real__ c_out, __imag__ c_out);
        ExpectComplexEqual(test_expected_outputs[i], actual);
    }
}

// ---------------------------------------------------------------------------
// Entry point for GoogleTest
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
