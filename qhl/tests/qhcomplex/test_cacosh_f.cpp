#if RUN_ON_HVX == 1
int main() { return 0; }
#else

/**
 * GoogleTest Migration Notes for test_cacosh_f.c:
 * --------------------------------------------
 * Original logic tested qhcomplex_cacosh_f with:
 *   - Positive cases (valid inputs)
 *   - Boundary / special cases (NaNs, signed zeros)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by explicit TEST looping inputs
 *   - Brace-pair init -> Replaced by valid C99 complex literals (a + b*QH_I)
 *   - Reference comparison -> Replaced by ExpectComplexNear() helper
 *
 * Note:
 *   To avoid macro collisions from qhcomplex.h ('complex', 'I'),
 *   we DO NOT include it in this test TU. We forward-declare the exact
 *   kernel signature using 'float _Complex' and use '__real__'/'__imag__'
 *   to compare results. This compiles cleanly on Clang/Hexagon.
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

// Fallback for M_PI if not provided by <cmath>
#ifndef M_PI
#  define M_PI 3.14159265358979323846f
#endif

// ---------------------------------------------------------------------------
// Forward declarations of the kernels (matching qhcomplex.h exactly)
// ---------------------------------------------------------------------------
extern "C" {
    // Scalar API under test
    float _Complex qhcomplex_cacosh_f(float _Complex z);

    // If you prefer using the library helpers, add these too (optional):
    // float qhcomplex_creal_f(float _Complex z);
    // float qhcomplex_cimag_f(float _Complex z);
}

// Safe imaginary unit for constructing C99 complex literals in C++.
// Hexagon/Clang accepts the 'fi' imaginary suffix as a GNU extension.
#ifndef QH_I
#  define QH_I (0.0f + 1.0fi)
#endif

// ---------------------------------------------------------------------------
// Helper: compare two float _Complex values (NaN/Inf + signed-zero aware)
// Uses compiler builtins __real__/__imag__ (no <complex.h> needed).
// ---------------------------------------------------------------------------
static void ExpectComplexNear(float _Complex got,
                              float _Complex expected,
                              float tol = 1e-5f) {
    float gr = __real__ got;
    float gi = __imag__ got;
    float er = __real__ expected;
    float ei = __imag__ expected;

    // Real part
    if (std::isnan(er)) {
        EXPECT_TRUE(std::isnan(gr)) << "Real part expected NaN";
    } else if (std::isinf(er)) {
        EXPECT_TRUE(std::isinf(gr)) << "Real part expected Inf";
        EXPECT_EQ(std::signbit(er), std::signbit(gr)) << "Real Inf sign mismatch";
    } else {
        if (er == 0.0f && gr == 0.0f) {
            // Accept both +0.0 and -0.0 as equal for the real part
        }
        EXPECT_NEAR(gr, er, tol) << "Real part mismatch";
    }

    // Imag part
    if (std::isnan(ei)) {
        EXPECT_TRUE(std::isnan(gi)) << "Imag part expected NaN";
    } else if (std::isinf(ei)) {
        EXPECT_TRUE(std::isinf(gi)) << "Imag part expected Inf";
        EXPECT_EQ(std::signbit(ei), std::signbit(gi)) << "Imag Inf sign mismatch";
    } else {
        if (ei == 0.0f && gi == 0.0f) {
            EXPECT_EQ(std::signbit(ei), std::signbit(gi)) << "Imag zero sign mismatch";
        }
        EXPECT_NEAR(gi, ei, tol) << "Imag part mismatch";
    }
}

// ---------------------------------------------------------------------------
// Test vectors (ported from legacy test_cacosh_f.c) using valid C99 literals
// ---------------------------------------------------------------------------
static const float _Complex kInputs[] = {
    0.0f + 0.0f * QH_I,
   -0.0f + 0.0f * QH_I,
    0.0f + NAN  * QH_I,
   -0.0f + NAN  * QH_I,
   10.5f + NAN  * QH_I,
  -10.5f + NAN  * QH_I,
    NAN  + 0.75f * QH_I,
    NAN  - 0.75f * QH_I,
    NAN  + NAN   * QH_I,
    0.7f + 1.2f  * QH_I,
   -2.0f - 3.0f  * QH_I,
    5.0f + 2.0f  * QH_I
};

static const float _Complex kExpected[] = {
    0.0f + (float)(M_PI * 0.5f) * QH_I,
    0.0f + (float)(M_PI * 0.5f) * QH_I,
    NAN  + NAN * QH_I,
    NAN  + NAN * QH_I,
    NAN  + NAN * QH_I,
    NAN  + NAN * QH_I,
    NAN  + NAN * QH_I,
    NAN  + NAN * QH_I,
    NAN  + NAN * QH_I,
    1.0927647857577371f + 1.1351827477151551f * QH_I,
   -1.9833870299165354f + 2.1414491111159960f * QH_I,
    2.370549f + 0.3865646f * QH_I
};

static const size_t kCount = sizeof(kInputs) / sizeof(kInputs[0]);

// ---------------------------------------------------------------------------
// Single test (replaces legacy macro-driven main) covering positives/boundaries
// ---------------------------------------------------------------------------
TEST(CacoshF, KnownValues) {
    for (size_t i = 0; i < kCount; ++i) {
        float _Complex out = qhcomplex_cacosh_f(kInputs[i]);  // scalar API
        ExpectComplexNear(out, kExpected[i], 1e-5f);
    }
}

// Optional standalone main (uncomment if// Optional standalone main (uncomment if needed)
 int main(int argc, char** argv) {
     ::testing::InitGoogleTest(&argc, argv);
     return RUN_ALL_TESTS();
 }
#endif // RUN_ON_HVX == 1
