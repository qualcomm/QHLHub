#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_ccosh_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_ccosh_f with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays of complex numbers)
 *   - Typical flow (a mixture of normal, NaN, and Infinity values)
 *   - Boundary checks (edge conditions such as +/-0.0, +/-INFINITY)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by explicit TEST case that iterates
 *                           over the input array, calls the kernel and
 *                           compares each result with the reference using
 *                           EXPECT_NEAR / EXPECT_TRUE(isnan) checks.
 *   - Test data arrays   -> Copied verbatim as static const C arrays.
 *   - Loop over sizes   -> Handled inside the TEST body (single fixed size).
 *   - Sentinel checks   -> Not required; direct comparison performed.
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
// ---------------------------------------------------------------------------
// Test vectors (identical to the legacy source)
// ---------------------------------------------------------------------------
static const std::complex<float> test_inputs[] = {
    {-2.0f, -3.0f},
    {NAN, NAN},
    {NAN, INFINITY},
    {NAN, INFINITY},
    {NAN, 10.0f},
    {NAN, 10.0f},
    {NAN, 0.0f},
    {NAN, -0.0f},
    {9.0f,NAN},
    {-9.0f,NAN},
    {INFINITY,NAN},
    {-INFINITY,NAN},
    {0.0f,NAN},
    {-0.0f,NAN},
    {6.75f,INFINITY},
    {-6.75f,INFINITY},
    {6.75f,-INFINITY},
    {-6.75f,-INFINITY},
    {INFINITY, 4.625f},
    {-INFINITY, 4.625f},
    {INFINITY, -4.625f},
    {-INFINITY, -4.625f},
    {INFINITY,INFINITY},
    {-INFINITY,INFINITY},
    {INFINITY,-INFINITY},
    {-INFINITY,-INFINITY},
    {INFINITY,0.0f},
    {-INFINITY,0.0f},
    {INFINITY,-0.0f},
    {-INFINITY,-0.0f},
    {0.0f,INFINITY},
    {-0.0f,INFINITY},
    {0.0f,-INFINITY},
    {-0.0f,-INFINITY},
    {0.0f,0.0f},
    {-0.0f,0.0f},
    {0.0f,-0.0f},
    {-0.0f,-0.0f}
};

static const std::complex<float> test_expected_outputs[] = {
    { -3.7245457f,  0.5118225f },
    { NAN       ,        NAN },
    { NAN       ,        NAN },
    { NAN       ,        NAN },
    { NAN       ,        NAN },
    { NAN       ,        NAN },
    { NAN       , -0.0000000f },
    { NAN       , -0.0000000f },
    { NAN       ,        NAN },
    { NAN       ,        NAN },
    { INFINITY  ,        NAN },
    { INFINITY  ,        NAN },
    { NAN       , -0.0000000f },
    { NAN       , -0.0000000f },
    { NAN       ,        NAN },
    { NAN       ,        NAN },
    { NAN       ,        NAN },
    { NAN       ,        NAN },
    { -INFINITY ,  -INFINITY },
    { -INFINITY ,   INFINITY },
    { -INFINITY ,   INFINITY },
    { -INFINITY ,  -INFINITY },
    { INFINITY  ,        NAN },
    { INFINITY  ,        NAN },
    { INFINITY  ,        NAN },
    { INFINITY  ,        NAN },
    { INFINITY  ,  0.0000000f },
    { INFINITY  , -0.0000000f },
    { INFINITY  , -0.0000000f },
    { INFINITY  ,  0.0000000f },
    { NAN       , -0.0000000f },
    { NAN       , -0.0000000f },
    { NAN       , -0.0000000f },
    { NAN       , -0.0000000f },
    { 1.0000000f ,  0.0000000f },
    { 1.0000000f , -0.0000000f },
    { 1.0000000f , -0.0000000f },
    { 1.0000000f ,  0.0000000f }
};

static const size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two float values taking NaN/Inf into account
// ---------------------------------------------------------------------------
static void ExpectFloatEqual(const std::complex<float>& got,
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
// Test suite for qhcomplex_ccosh_f
// ---------------------------------------------------------------------------
class CcoshFTest : public ::testing::Test {
protected:
    // Buffers used by the tests
    std::complex<float> out_buf[TEST_INPUTS_CNT];

    void SetUp() override {
        // No special setup required
    }
};

// ---------------------------------------------------------------------------
// Valid inputs – compare against reference outputs
// ---------------------------------------------------------------------------
TEST_F(CcoshFTest, ValidInputs) {
    // Call the kernel
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        _Complex float c_in;
        __real__ c_in = test_inputs[i].real();
        __imag__ c_in = test_inputs[i].imag();		
        _Complex float c_out = qhcomplex_ccosh_f(c_in);
        //EXPECT_EQ(ret, 0) << "Function should succeed for valid inputs";
        std::complex<float> actual(__real__ c_out, __imag__ c_out);
		ExpectFloatEqual(test_expected_outputs[i],actual);
	}		
/*     int ret = qhcomplex_ccosh_f(test_inputs, out_buf, TEST_INPUTS_CNT);
    EXPECT_EQ(ret, 0);

    // Verify each element
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        const float complex &got = out_buf[i];
        const float complex &ref = test_expected_outputs[i];

        ExpectFloatEqual(crealf(got), crealf(ref));
        ExpectFloatEqual(cimagf(got), cimagf(ref));
    } */
}

// ---------------------------------------------------------------------------
// Entry point for standalone execution
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
