#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_clog_f.c
 * -------------------------------------------------
 * Original logic tested qhcomplex_clog_f (complex natural logarithm) with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays of complex numbers)
 *   - Typical flow (wide range of real/imag values, including infinities)
 *   - Boundary checks (NaNs, signed zeros, infinities)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by explicit calls to qhcomplex_clog_f
 *   - Test data arrays      -> Kept as static const C++ arrays
 *   - Loop over sizes       -> Single test covering the full array size
 *   - Result comparison     -> EXPECT_NEAR for finite values,
 *                              EXPECT_TRUE(isnan) / EXPECT_TRUE(isinf) for special cases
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

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif
// ---------------------------------------------------------------------------
// Test data (copied from the legacy C file)
// ---------------------------------------------------------------------------
static const std::complex<float> test_inputs[] = {
    {-0.0f,0.0f},
    {-0.0f,-0.0f},
    {0.0f,0.0f},
    {0.0f,-0.0f},
    {-INFINITY,INFINITY},
    {-INFINITY,-INFINITY},
    {INFINITY,INFINITY},
    {INFINITY,-INFINITY},
    {0.0f, INFINITY},
    {3.0f, INFINITY},
    {-0.0f, INFINITY},
    {-3.0f, INFINITY},
    {0.0f,-INFINITY},
    {3.0f,-INFINITY},
    {-0.0f,-INFINITY},
    {-3.0f,-INFINITY},
    {-INFINITY,0.0f},
    {-INFINITY,1.0f},
    {-INFINITY,-0.0f},
    {-INFINITY,-1.0f},
    {INFINITY,0.0f},
    {INFINITY,1.0f},
    {INFINITY,-0.0f},
    {INFINITY,-1.0f},
    {INFINITY, NAN},
    {-INFINITY, NAN},
    {NAN, INFINITY},
    {NAN, -INFINITY},
    {0.0f, NAN},
    {3.0f, NAN},
    {-0.0f, NAN},
    {-3.0f, NAN},
    {NAN, 0.0f},
    {NAN, 5.0f},
    {NAN,-0.0f},
    {NAN,-5.0f},
    {NAN, NAN},
    {-2.0f, -3.0f},
    {5.0f, 2.0f},
    {30.0f, 30.0f},
    {500.0f, 0.1f},
    {-5.0f, 2.0f},
    {-30.0f, 30.0f},
    {-500.0f, 0.1f},
    {-5.0f, -2.0f},
    {-30.0f, -30.0f},
    {-500.0f, -0.1f},
    {5.0f, -2.0f},
    {30.0f, -30.0f}
};

static const std::complex<float> test_expected_outputs[] = {
    {-INFINITY,M_PI},
    {-INFINITY,-M_PI},
    {-INFINITY,0.0},
    {-INFINITY,-0.0},
    {INFINITY,M_PI*(3.0/4.0)},
    {INFINITY,-M_PI*(3.0/4.0)},
    {INFINITY,M_PI*(1.0/4.0)},
    {INFINITY,-M_PI*(1.0/4.0)},
    {INFINITY,M_PI*(1.0/2.0)},
    {INFINITY,M_PI*(1.0/2.0)},
    {INFINITY,M_PI*(1.0/2.0)},
    {INFINITY,M_PI*(1.0/2.0)},
    {INFINITY,M_PI*(-1.0/2.0)},
    {INFINITY,M_PI*(-1.0/2.0)},
    {INFINITY,M_PI*(-1.0/2.0)},
    {INFINITY,M_PI*(-1.0/2.0)},
    {INFINITY,M_PI},
    {INFINITY,M_PI},
    {INFINITY,-M_PI},
    {INFINITY,-M_PI},
    {INFINITY,0.0},
    {INFINITY,0.0},
    {INFINITY,-0.0},
    {INFINITY,-0.0},
    {INFINITY,NAN},
    {INFINITY,NAN},
    {INFINITY,NAN},
    {INFINITY,NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {1.28247468f, -2.1587990f},
    {1.68365f, 0.380506f},
    {3.747771f, 0.7853982f},
    {6.214608118f, 0.00019999f},
    {1.68365f, 2.761086f},
    {3.747771f, 2.356194f},
    {6.214608118f, 3.1413926536f},
    {1.68365f, -2.761086f},
    {3.747771f,-2.356194f},
    {6.214608118f, -3.1413926536f},
    {1.68365f, -0.380506f},
    {3.747771f, -0.7853982f}
};

static const size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two std::complex<float> values respecting NaN/Inf semantics
// ---------------------------------------------------------------------------
static void ExpectComplexNear(const std::complex<float>& actual,
                              const std::complex<float>& expected,
                              float tol = 1e-5f) {
    // Real part
    if (std::isnan(expected.real())) {
        EXPECT_TRUE(std::isnan(actual.real())) << "Real part expected NaN";
    } else if (std::isinf(expected.real())) {
        EXPECT_TRUE(std::isinf(actual.real())) << "Real part expected Inf";
        EXPECT_EQ(std::signbit(expected.real()), std::signbit(actual.real()))
            << "Real part Inf sign mismatch";
    } else {
        EXPECT_NEAR(actual.real(), expected.real(), tol) << "Real part mismatch";
    }

    // Imaginary part
    if (std::isnan(expected.imag())) {
        EXPECT_TRUE(std::isnan(actual.imag())) << "Imag part expected NaN";
    } else if (std::isinf(expected.imag())) {
        EXPECT_TRUE(std::isinf(actual.imag())) << "Imag part expected Inf";
        EXPECT_EQ(std::signbit(expected.imag()), std::signbit(actual.imag()))
            << "Imag part Inf sign mismatch";
    } else {
        EXPECT_NEAR(actual.imag(), expected.imag(), tol) << "Imag part mismatch";
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhcomplex_clog_f (scalar API)
// ---------------------------------------------------------------------------
TEST(CLogF, ValidOutputs) {
    std::complex<float> out[TEST_INPUTS_CNT];

    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        // Build C99 complex from std::complex<float> input
        _Complex float c_in;
        __real__ c_in = test_inputs[i].real();
        __imag__ c_in = test_inputs[i].imag();

        // Scalar API: float complex qhcomplex_clog_f(float complex z);
        _Complex float c_out = qhcomplex_clog_f(c_in);

        // Convert result back to std::complex<float>
        float re = __real__ c_out;
        float im = __imag__ c_out;
        out[i] = std::complex<float>(re, im);
    }

    // Verify each element against the reference
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        ExpectComplexNear(out[i], test_expected_outputs[i], 1e-4f);
    }
}

// ---------------------------------------------------------------------------
// Main entry point for GoogleTest
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
