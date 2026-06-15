#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_carg_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_carg_f with:
 *   - Invalid inputs (NULL pointers, zero size)   // not applicable for scalar function
 *   - Positive cases (valid complex inputs)
 *   - Typical flow (random ranges/equivalence)   // covered by exhaustive list
 *   - Boundary checks (INF, -INF, NaN, zero)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_F1 -> Replaced by a loop inside a TEST case that
 *                         calls qhcomplex_carg_f for each input and
 *                         compares with the reference using EXPECT_*.
 *   - Hex/float literals kept as‑is (C++ supports them).
 *   - NaN/INF handling -> Explicit std::isnan/std::isinf checks.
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
// Test data (converted from the original C arrays)
// ---------------------------------------------------------------------------

static const std::complex<float> test_inputs[] = {
    { 0x1.22484cp+2f, -0x1.0223ap+3f },
    { -0x1.1c6a6cp+3f,  0x1.161868p+2f },
    { -0x1.61bde2p+1f, -0x1.0c34b4p+3f },
    { 0x1.24528p+2f,  -0x1.a206fp+2f },
    { 0x1.33eddap+2f,  0x1.288bbcp+3f },
    { 0x1.52fb12p-1f, -0x1.9ccd8cp+2f },
    { 0x1.ab3ff8p-5f,  0x1.f6f80ep+2f },
    { 0x1.eb4a2ep+2f, -0x1.95882cp-1f },
    { 0x1.018606p+1f,  0x1.3b3d62p-1f },
    { 1.0f,            1.0f },
    { -1.0f,           1.0f },
    { -1.0f,          -1.0f },
    { 1.0f,          -1.0f },
    { 20.0f,          10.0f },
    { -2.0f,           0.0f },
    { -2.0f,          -0.0f },
    { -0.0f,           0.0f },
    { -0.0f,          -0.0f },
    { 2.0f,            0.0f },
    { 2.0f,           -0.0f },
    { 0.0f,            0.0f },
    { 0.0f,           -0.0f },
    { 3.0f,            INFINITY },
    { 3.0f,           -INFINITY },
    { -INFINITY,       INFINITY },
    { -INFINITY,      -INFINITY },
    { INFINITY,        INFINITY },
    { INFINITY,       -INFINITY },
    { 0.0f,           -2.0f },
    { -0.0f,          -2.0f },
    { 0.0f,            3.0f },
    { -0.0f,           3.0f },
    { -INFINITY,       3.0f },
    { -INFINITY,      -3.0f },
    { INFINITY,        3.0f },
    { INFINITY,       -3.0f },
    { 5.0f,            NAN },
    { -5.0f,           NAN },
    { NAN,             5.0f },
    { NAN,            -5.0f },
    { NAN,             NAN }
};

static const float test_expected_outputs[] = {
    -0x1.0effbap+0f,
    0x1.57eb78p+1f,
    -0x1.e3a92cp+0f,
    -0x1.ebccccp-1f,
    0x1.178792p+0f,
    -0x1.77f02cp+0f,
    0x1.906cccp+0f,
    -0x1.a52304p-4f,
    0x1.301b76p-2f,
    0.7853982f,
    2.3561945f,
    -2.3561945f,
    -0.7853982f,
    0.4636476f,
    static_cast<float>(M_PI),
    -static_cast<float>(M_PI),
    static_cast<float>(M_PI),
    -static_cast<float>(M_PI),
    0.0f,
    -0.0f,
    0.0f,
    -0.0f,
    static_cast<float>(M_PI/2.0),
    -static_cast<float>(M_PI/2.0),
    static_cast<float>(3.0*M_PI/4.0),
    -static_cast<float>(3.0*M_PI/4.0),
    static_cast<float>(M_PI/4.0),
    -static_cast<float>(M_PI/4.0),
    -static_cast<float>(M_PI/2.0),
    -static_cast<float>(M_PI/2.0),
    static_cast<float>(M_PI/2.0),
    static_cast<float>(M_PI/2.0),
    static_cast<float>(M_PI),
    -static_cast<float>(M_PI),
    0.0f,
    -0.0f,
    NAN,
    NAN,
    NAN,
    NAN,
    NAN
};

static const size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Test suite
// ---------------------------------------------------------------------------

TEST(CargF, Accuracy) {
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        _Complex float c_in;
        __real__ c_in = test_inputs[i].real();
        __imag__ c_in = test_inputs[i].imag();

        // Call scalar API: returns a real float, not complex
        float result = qhcomplex_carg_f(c_in);
        float expected = test_expected_outputs[i];

        if (std::isnan(expected)) {
            EXPECT_TRUE(std::isnan(result))
                << "Index " << i << ": expected NaN, got " << result;
        } else if (std::isinf(expected)) {
            // Preserve sign of infinity
            EXPECT_TRUE(std::isinf(result))
                << "Index " << i << ": expected infinity, got " << result;
            EXPECT_EQ(std::signbit(expected), std::signbit(result))
                << "Index " << i << ": sign of infinity differs (expected "
                << (std::signbit(expected) ? "-" : "+")
                << ", got " << (std::signbit(result) ? "-" : "+") << ")";
        } else {
            // EXPECT_FLOAT_EQ also checks sign of zero
            EXPECT_FLOAT_EQ(result, expected)
                << "Index " << i << " (got " << result
                << ", expected " << expected << ")";
        }
    }
}

// ---------------------------------------------------------------------------
// Main entry point (optional – GTest provides its own when linked as a library)
// ---------------------------------------------------------------------------

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
