#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_csqrt_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_csqrt_f with:
 *   - Positive cases (valid complex inputs)
 *   - Typical flow (various ranges, special values)
 *   - Boundary checks (infinities, NaNs, signed zeros)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by a TEST that iterates over the
 *     static input/expected arrays and checks each result.
 *   - Complex literals -> Replaced by std::complex<float>.
 *   - Equality checks -> Replaced by EXPECT_TRUE/EXPECT_NEAR with
 *     appropriate handling for NaN and signed infinities.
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

static const _Complex float test_inputs[] = {
    {0.0f,0.0f},
    {0.0f,-0.0f},
    {-0.0f,0.0f},
    {-0.0f,-0.0f},
    {-INFINITY,0.0f},
    {-INFINITY,6.0f},
    {-INFINITY,-0.0f},
    {-INFINITY,-6.0f},
    {INFINITY,0.0f},
    {INFINITY,6.0f},
    {INFINITY,-0.0f},
    {INFINITY,-6.0f},
    {0.0f, INFINITY},
    {4.0f, INFINITY},
    {INFINITY,INFINITY},
    {-0.0f, INFINITY},
    {-4.0f, INFINITY},
    {-INFINITY,INFINITY},
    {0.0f, -INFINITY},
    {4.0f, -INFINITY},
    {INFINITY,-INFINITY},
    {-0.0f, -INFINITY},
    {-4.0f, -INFINITY},
    {-INFINITY,-INFINITY},
    {-INFINITY, NAN},
    {INFINITY, NAN},
    {0.0f, NAN},
    {1.0f, NAN},
    {-0.0f, NAN},
    {-1.0f, NAN},
    {NAN,0.0f},
    {NAN,8.0f},
    {NAN,-0.0f},
    {NAN,-8.0f},
    {NAN, NAN},
    {16.0f, -30.0f},
    {-1.0f, 0.0f},
    {0.0f, 2.0f},
    {119.0f, 120.0f},
    {0.7f, 1.2f},
    {2.0f, -3.0f},
    {-2.0f, 3.0f}
};

static const _Complex float test_expected_outputs[] = {
    {0.0f, 0.0f},
    {0.0f, -0.0f},
    {0.0f, 0.0f},
    {0.0f, -0.0f},
    {0.0f, INFINITY},
    {0.0f, INFINITY},
    {0.0f, -INFINITY},
    {0.0f, -INFINITY},
    {INFINITY, 0.0f},
    {INFINITY, 0.0f},
    {INFINITY, -0.0f},
    {INFINITY, -0.0f},
    {INFINITY, INFINITY},
    {INFINITY, INFINITY},
    {INFINITY, INFINITY},
    {INFINITY, INFINITY},
    {INFINITY, INFINITY},
    {INFINITY, INFINITY},
    {INFINITY, -INFINITY},
    {INFINITY, -INFINITY},
    {INFINITY, -INFINITY},
    {INFINITY, -INFINITY},
    {INFINITY, -INFINITY},
    {INFINITY, -INFINITY},
    {NAN,-INFINITY},
    {INFINITY, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {5.0f,-3.0f},
    {0.0f, 1.0f},
    {1.0f, 1.0f},
    {12.0f, 5.0f},
    {1.0220676100300265f, 0.5870453129635652f},
    {1.6741492280355400f, -0.8959774761298381f},
    {0.8959774761298381f, 1.6741492280355400f}
};

static constexpr size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// Helper to compare two float values taking NaN and signed infinities into account.
static void ExpectFloatEqual(float got, float expected) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(got)) << expected << " expected NaN but got " << got;
    } else if (std::isinf(expected)) {
        EXPECT_TRUE(std::isinf(got)) << expected << " expected Inf but got " << got;
        // signbit: true for negative, false for positive
        EXPECT_EQ(std::signbit(expected), std::signbit(got))
            << expected << " sign mismatch (expected " << (std::signbit(expected) ? "-" : "+")
            << "Inf, got " << (std::signbit(got) ? "-" : "+") << "Inf)";
    } else {
        // Use a relative tolerance suitable for single‑precision
        const float kTol = 1e-5f;
        EXPECT_NEAR(got, expected, kTol) << expected << " differs";
    }
}

// Compare two complex numbers component‑wise with the above helper.
static void ExpectComplexEqual(const _Complex float& got,
                               const _Complex float& exp) {
	float got_re = __real__ got;
	float got_im = __imag__ got;
	float exp_re = __real__ exp;
	float exp_im = __imag__ exp;								   
    ExpectFloatEqual(got_re, exp_re);
    ExpectFloatEqual(got_im, exp_im);
}

// Test suite for qhcomplex_csqrt_f
TEST(CsqrtF, Accuracy) {
    ASSERT_EQ(TEST_INPUTS_CNT,
              sizeof(test_expected_outputs) / sizeof(test_expected_outputs[0]))
        << "Input and expected output arrays must have the same length";

    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        _Complex float result = qhcomplex_csqrt_f(test_inputs[i]);
        ExpectComplexEqual(result, test_expected_outputs[i]);
    }
}

// Entry point for standalone execution
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
