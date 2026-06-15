#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_catanh_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_catanh_f with:
 *   - Positive cases (valid complex inputs)
 *   - Typical flow (range of finite, infinite and NaN values)
 *   - Boundary checks (sign of zero, infinities, NaNs)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by a loop inside a TEST case that
 *                           calls qhcomplex_catanh_f for each element
 *                           and compares the result with the reference
 *                           using EXPECT_* assertions.
 *   - Complex literals -> Replaced by std::complex<float> literals.
 *   - NaN/Infinity handling -> Checked with std::isnan and std::isinf,
 *                              using EXPECT_TRUE / EXPECT_FALSE as needed.
 *   - Array size macro -> Replaced by constexpr size_t.
 */

#include <gtest/gtest.h>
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

#include <complex>

#ifndef M_PI
#define M_PI 3.14159265358979323846f
#endif

// Helper to compare two std::complex<float> values respecting NaN/Inf semantics.
static void ExpectComplexEq(const std::complex<float>& got,
                            const std::complex<float>& expected,
                            const char* msg = nullptr) {
    // Real part
    if (std::isnan(expected.real())) {
        EXPECT_TRUE(std::isnan(got.real())) << (msg ? msg : "") << " (real part NaN)";
    } else {
        EXPECT_FLOAT_EQ(got.real(), expected.real()) << (msg ? msg : "") << " (real part)";
    }

    // Imaginary part
    if (std::isnan(expected.imag())) {
        EXPECT_TRUE(std::isnan(got.imag())) << (msg ? msg : "") << " (imag part NaN)";
    } else {
        EXPECT_FLOAT_EQ(got.imag(), expected.imag()) << (msg ? msg : "") << " (imag part)";
    }
}

// ---------------------------------------------------------------------------
// Test data – copied verbatim from the legacy C test (converted to std::complex)
static const std::complex<float> test_inputs[] = {
    {0.0f,0.0f},
    {-0.0f,0.0f},
    {0.0f,-0.0f},
    {-0.0f,-0.0f},
    {INFINITY,INFINITY},
    {INFINITY,-INFINITY},
    {-INFINITY,INFINITY},
    {-INFINITY,-INFINITY},
    {-10.0f, INFINITY},
    {-10.0f,-INFINITY},
    {-0.0f, INFINITY},
    {-0.0f, -INFINITY},
    {0.0f, INFINITY},
    {0.0f,-INFINITY},
    {0.1f, INFINITY},
    {0.1f, -INFINITY},
    {-INFINITY,0.0f},
    {-INFINITY,-0.0f},
    {-INFINITY,100.0f},
    {-INFINITY,-100.0f},
    {INFINITY, 0.0f},
    {INFINITY, -0.0f},
    {INFINITY, 0.5f},
    {INFINITY, -0.5f},
    { 0.0f,NAN},
    { -0.0f,NAN},
    {INFINITY, NAN},
    {-INFINITY, NAN},
    {NAN,0.0},
    {NAN,-0.0},
    {NAN,INFINITY},
    {NAN,-INFINITY},
    {10.5f, NAN},
    {-10.5f, NAN},
    {NAN,0.75f},
    {NAN,-0.75f},
    {NAN, NAN},
    {0.7f, 1.2f},
    {-2.0f, -3.0f}
};

static const std::complex<float> test_expected_outputs[] = {
    {0.0f, 0.0f},
    {-0.0f, 0.0f},
    {0.0f, -0.0f},
    {-0.0f, -0.0f},
    {0.0f,M_PI*(1.0f/2.0f)},
    {0.0f,-M_PI*(1.0f/2.0f)},
    {-0.0f,M_PI*(1.0f/2.0f)},
    {-0.0f,-M_PI*(1.0f/2.0f)},
    {-0.0f,M_PI*(1.0f/2.0f)},
    {-0.0f,-M_PI*(1.0f/2.0f)},
    {-0.0f,M_PI*(1.0f/2.0f)},
    {-0.0f,-M_PI*(1.0f/2.0f)},
    {0.0f,M_PI*(1.0f/2.0f)},
    {0.0f,-M_PI*(1.0f/2.0f)},
    {0.0f,M_PI*(1.0f/2.0f)},
    {0.0f,-M_PI*(1.0f/2.0f)},
    {-0.0f,M_PI*(1.0f/2.0f)},
    {-0.0f,-M_PI*(1.0f/2.0f)},
    {-0.0f,M_PI*(1.0f/2.0f)},
    {-0.0f,-M_PI*(1.0f/2.0f)},
    {0.0f,M_PI*(1.0f/2.0f)},
    {0.0f,-M_PI*(1.0f/2.0f)},
    {0.0f,M_PI*(1.0f/2.0f)},
    {0.0f,-M_PI*(1.0f/2.0f)},
    {0.0f, NAN},
    {-0.0f, NAN},
    {0.0f, NAN},
    {-0.0f, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {0.0f,M_PI*(1.0f/2.0f)},
    {0.0f,-M_PI*(1.0f/2.0f)},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {0.2600749516525135959200648705635915f,0.97024030779509898497385130162655963f},
    {-0.14694666862487792968f,-1.33897244930267333984f}
};

constexpr size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Test suite for qhcomplex_catanh_f
TEST(CatanhF, ValidInputs) {
    static_assert(TEST_INPUTS_CNT == sizeof(test_expected_outputs) / sizeof(test_expected_outputs[0]),
                  "Input and expected output arrays must have the same length");

    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
		_Complex float c_in;
        __real__ c_in = test_inputs[i].real();
        __imag__ c_in = test_inputs[i].imag();	
		
		_Complex float c_out = qhcomplex_catanh_f(c_in);

		// Convert C99 complex result to std::complex<float>
		std::complex<float> got(__real__ c_out, __imag__ c_out);
		const std::complex<float>& expected = test_expected_outputs[i];

        // Build a helpful message in case of failure
        std::ostringstream msg;
        msg << "Mismatch at index " << i
            << " (input = {" << test_inputs[i].real() << ", " << test_inputs[i].imag() << "})";

        ExpectComplexEq(got, expected, msg.str().c_str());
    }
}

// ---------------------------------------------------------------------------
// Main entry point for the test binary
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
