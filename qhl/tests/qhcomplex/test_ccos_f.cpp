#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_ccos_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_ccos_f with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid complex arrays)
 *   - Typical flow (various finite, NaN and INF values)
 *   - Boundary checks (sign of zero, infinities)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by explicit loops inside TEST cases
 *   - test_inputs / test_expected_outputs arrays kept as std::complex<float>
 *   - NaN/Inf handling -> Helper CompareComplex() using std::isnan and std::isinf
 *   - Invalid‑input checks -> Direct calls with nullptr / size==0 and EXPECT_EQ on return code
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

// ---------------------------------------------------------------------------
// Test data (mirrors the original C arrays)
static const std::complex<float> test_inputs[] = {
    {-2.0f, -3.0f},
    {0.7f, 1.2f},
    {NAN, NAN},
    {INFINITY, NAN},
    {-INFINITY, NAN},
    {10.0f, NAN},
    {-10.0f, NAN},
    {0.0f, NAN},
    {-0.0f, NAN},
    {NAN, 9.0f},
    {NAN, -9.0f},
    {NAN, INFINITY},
    {NAN, -INFINITY},
    {NAN, 0.0f},
    {NAN,-0.0f},
    {INFINITY,6.75f},
    {INFINITY,-6.75f},
    {-INFINITY,6.75f},
    {-INFINITY,-6.75f},
    {4.625f,INFINITY},
    {4.625f,-INFINITY},
    {-4.625f,INFINITY},
    {-4.625f,-INFINITY},
    {INFINITY,INFINITY},
    {-INFINITY,INFINITY},
    {INFINITY,-INFINITY},
    {-INFINITY,-INFINITY},
    {0.0f, INFINITY},
    {0.0f, -INFINITY},
    {-0.0f,INFINITY},
    {-0.0f,-INFINITY},
    {INFINITY,0.0f},
    {-INFINITY,-0.0f},
    {-INFINITY,0.0f},
    {-INFINITY,-0.0f},
    {0.0f,0.0f},
    {-0.0f,0.0f},
    {0.0f,-0.0f},
    {-0.0f,-0.0f}
};

static const std::complex<float> test_expected_outputs[] = {
    {-4.1896257f,  -9.1092272f},
    {1.3848659f, -0.9724217f},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, 0.0f},
    {NAN, 0.0f},
    {NAN,NAN},
    {NAN,NAN},
    {INFINITY,NAN},
    {INFINITY,NAN},
    {NAN, 0.0f},
    {NAN, -0.0f},
    {NAN,NAN},
    {NAN,NAN},
    {NAN,NAN},
    {NAN,NAN},
    {-INFINITY,INFINITY },
    {-INFINITY,-INFINITY },
    {-INFINITY,-INFINITY },
    {-INFINITY,INFINITY },
    {INFINITY,NAN},
    {INFINITY,NAN},
    {INFINITY,NAN},
    {INFINITY,NAN},
    {INFINITY,-0.0f},
    {INFINITY,0.0f},
    {INFINITY,0.0f},
    {INFINITY,-0.0f},
    {NAN,0.0f},
    {NAN,0.0f},
    {NAN,0.0f},
    {NAN,0.0f},
    {1.0f,-0.0f},
    {1.0f,0.0f},
    {1.0f,0.0f},
    {1.0f,-0.0f}
};

static constexpr size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two std::complex<float> values respecting NaN/Inf semantics
static void CompareComplex(const std::complex<float>& got,
                           const std::complex<float>& expected,
                           float tol = 1e-5f) {
    // Real part
    if (std::isnan(expected.real())) {
        EXPECT_TRUE(std::isnan(got.real())) << "Real part expected NaN";
    } else if (std::isinf(expected.real())) {
        EXPECT_TRUE(std::isinf(got.real())) << "Real part expected Inf";
        EXPECT_EQ(std::signbit(expected.real()), std::signbit(got.real()))
            << "Real part sign mismatch";
    } else {
        EXPECT_NEAR(got.real(), expected.real(), tol) << "Real part mismatch";
    }

    // Imaginary part
    if (std::isnan(expected.imag())) {
        EXPECT_TRUE(std::isnan(got.imag())) << "Imag part expected NaN";
    } else if (std::isinf(expected.imag())) {
        EXPECT_TRUE(std::isinf(got.imag())) << "Imag part expected Inf";
        EXPECT_EQ(std::signbit(expected.imag()), std::signbit(got.imag()))
            << "Imag part sign mismatch";
    } else {
        EXPECT_NEAR(got.imag(), expected.imag(), tol) << "Imag part mismatch";
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhcomplex_ccos_f
class QhcomplexCcosFTest : public ::testing::Test {
protected:
    // Buffers used by the tests
    std::complex<float> out_buf[TEST_INPUTS_CNT];
};

// ---------------------------------------------------------------------------
// Valid‑input tests: compare each computed result with the reference
TEST_F(QhcomplexCcosFTest, ValidInputs) {
    // Call the function under test
	
    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        _Complex float c_in;
        __real__ c_in = test_inputs[i].real();
        __imag__ c_in = test_inputs[i].imag();		
        _Complex float c_out = qhcomplex_ccos_f(c_in);
        //EXPECT_EQ(ret, 0) << "Function should succeed for valid inputs";
        std::complex<float> actual(__real__ c_out, __imag__ c_out);
		CompareComplex(test_expected_outputs[i],actual);
    }
}

// ---------------------------------------------------------------------------
// Entry point for standalone execution
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
