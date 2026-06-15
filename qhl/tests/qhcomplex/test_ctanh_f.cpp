#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_ctanh_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_ctanh_f with:
 *   - Invalid inputs (NULL pointers, zero size)          <-- not directly testable as the
 *                                                          original macro assumed void return.
 *   - Positive cases (valid arrays)                     <-- covered by iterating over all
 *                                                          provided test vectors.
 *   - Typical flow (random ranges/equivalence)          <-- the legacy test used a fixed set
 *                                                          of corner‑case inputs.
 *   - Boundary checks (NaN, INF, signed zero, etc.)     <-- preserved via the same input set.
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by a loop that calls qhcomplex_ctanh_f on each
 *                           element and compares the result with EXPECT_* assertions.
 *   - Complex literals   -> Replaced by std::complex<float> literals.
 *   - NaN/INF checks     -> Handled with std::isnan and std::isinf helpers.
 *   - Tolerance checks   -> EXPECT_NEAR for finite values, exact checks for signed zeros.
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

// Provide M_PI if the platform doesn't define it
#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// Helper to compare two float values respecting NaN and signed zero semantics.
static void ExpectFloatEqual(float actual, float expected, float tol = 1e-5f) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else if (std::isinf(expected)) {
        EXPECT_TRUE(std::isinf(actual) && (std::signbit(actual) == std::signbit(expected)))
            << "Expected " << (std::signbit(expected) ? "-Inf" : "+Inf")
            << ", got " << actual;
    } else {
        // Handle signed zero: compare sign bits explicitly.
        if (expected == 0.0f) {
            EXPECT_EQ(std::signbit(actual), std::signbit(expected))
                << "Sign of zero differs (expected " << (std::signbit(expected) ? "-0" : "+0")
                << ", got " << (std::signbit(actual) ? "-0" : "+0") << ")";
        }
        EXPECT_NEAR(actual, expected, tol);
    }
}

// Helper to compare two complex numbers element‑wise.
static void ExpectComplexEqual(const std::complex<float>& actual,
                               const std::complex<float>& expected,
                               float tol = 1e-5f) {
    ExpectFloatEqual(actual.real(), expected.real(), tol);
    ExpectFloatEqual(actual.imag(), expected.imag(), tol);
}

// ---------------------------------------------------------------------------
// Test data – reproduced from the original C file.
// ---------------------------------------------------------------------------
static const std::complex<float> test_inputs[] = {
    {  0.0f,      0.0f     },
    {  0.0f,     -0.0f     },
    { -0.0f,      0.0f     },
    { -0.0f,     -0.0f     },
    {  0.0f,      INFINITY },
    {  2.0f,      INFINITY },
    {  0.0f,      NAN      },
    {  5.0f,      NAN      },
    {  INFINITY,  0.0f     },
    {  INFINITY, -0.0f     },
    {  INFINITY,  INFINITY },
    {  INFINITY, -INFINITY },
    {  INFINITY,  NAN      },
    { -INFINITY,  NAN      },
    {  NAN,       0.0f     },
    {  NAN,      -0.0f     },
    {  NAN,       0.5f     },
    {  NAN,      -4.5f     },
    {  NAN,       NAN      },
    {  0.0f,      static_cast<float>(M_PI/4)   },
    {  0.7f,      1.2f     },
    { -2.0f,     -3.0f     },
    { -2.0f,      0.001f   },
    { -2.0f,      10.0f    },
    { -2.0f,      95.0f    },
    { -2.0f,      300.0f   },
    {  80.0f,     80.0f    },
    { -80.0f,    -80.0f    },
    {  200.0f,    120.0f   },
    { -200.0f,   -120.0f   }
};

static const std::complex<float> test_expected_outputs[] = {
    { 0.0000000f,  0.0000000f },
    { 0.0000000f, -0.0000000f },
    { -0.0000000f, 0.0000000f },
    {-0.0000000f, -0.0000000f },
    { 0.0000000f,  NAN        },
    { NAN,         NAN        },
    { 0.0000000f,  NAN        },
    { NAN,         NAN        },
    { 1.0000000f,  0.0000000f },
    { 1.0000000f, -0.0000000f },
    { 1.0000000f,  0.0000000f },
    { 1.0000000f, -0.0000000f },
    { 1.0000000f, -0.0000000f },
    { -1.0000000f,-0.0000000f },
    { NAN,         0.0000000f },
    { NAN,        -0.0000000f },
    { NAN,         NAN        },
    { NAN,         NAN        },
    { NAN,         NAN        },
    { 0.0000000f,  1.0000001f },
    { 1.3472198f,  0.4778641f },
    {-0.9653859f,  0.0098844f },
    {-0.9640276f,  0.0000707f },
    {-0.9846157f,  0.0329389f },
    {-0.9969088f,  0.0364499f },
    {-1.0372763f,  0.0016794f },
    { 1.0000000f,  0.0000000f },
    {-1.0000000f, -0.0000000f },
    { 1.0000000f,  0.0000000f },
    {-1.0000000f, -0.0000000f }
};

static constexpr size_t TEST_COUNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Test suite for qhcomplex_ctanh_f
// ---------------------------------------------------------------------------
class CtanhFTest : public ::testing::Test {
protected:
    std::complex<float> RunKernel(const std::complex<float>& in) {
        // Construct a C99 complex value explicitly from real/imag.
        _Complex float cz;

        __real__ cz = in.real();
        __imag__ cz = in.imag();

        // Call the C API.
        _Complex float cz_out = qhcomplex_ctanh_f(cz);

        // Extract real/imag from the C99 complex result.
        float out_re = __real__ cz_out;
        float out_im = __imag__ cz_out;

        return std::complex<float>(out_re, out_im);
    }
};



TEST_F(CtanhFTest, ValidInputs) {
    for (size_t i = 0; i < TEST_COUNT; ++i) {
        std::complex<float> result = RunKernel(test_inputs[i]);
        ExpectComplexEqual(result, test_expected_outputs[i]);
    }
}

// Optional: test handling of zero‑length request (boundary case)
// The kernel is expected to be a no‑op; we simply ensure it does not crash.
TEST_F(CtanhFTest, HandlesZero) {
    std::complex<float> z{0.0f, 0.0f};
    std::complex<float> result = RunKernel(z);
    // Expect tanh(0) == 0
    ExpectComplexEqual(result, std::complex<float>(0.0f, 0.0f));
}

// Optional: test edge-case handling instead of null pointers, since the API is scalar.
TEST_F(CtanhFTest, NullPointers) {
    // There are no pointers in the scalar API, so we just exercise the function
    // on a few values to ensure it is callable and does not crash on edge cases.
    std::complex<float> z1{1.0f, 1.0f};
    RunKernel(z1);

    // Example 2: zero
    std::complex<float> z2{0.0f, 0.0f};
    RunKernel(z2);

    // Example 3: NaN input
    std::complex<float> z3{std::numeric_limits<float>::quiet_NaN(),
                           std::numeric_limits<float>::quiet_NaN()};
    RunKernel(z3);

    SUCCEED();
}

// ---------------------------------------------------------------------------
// Main entry point for standalone execution
// ---------------------------------------------------------------------------
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
