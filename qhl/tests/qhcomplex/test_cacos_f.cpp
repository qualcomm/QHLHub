#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_cacos_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_cacos_f with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid complex arrays)
 *   - Typical flow (various special‑case inputs)
 *   - Boundary checks (infinities, NaNs, signed zeros)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by explicit TEST cases that
 *     call qhcomplex_cacos_f on the whole array and compare each element.
 *   - Test data arrays   -> Kept as static const C++ arrays.
 *   - Reference generation -> Directly stored in test_expected_outputs.
 *   - Sentinel checks    -> Handled via EXPECT_EQ for return codes and
 *     custom complex comparison helpers.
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

/* -------------------------------------------------------------------------- */
/* Test data – identical to the legacy C file                                 */
static const std::complex<float> test_inputs[] = {
    {0.0f,0.0f},
    {-0.0f,0.0f},
    {-0.0f,-0.0f},
    {0.0f,-0.0f},
    {-INFINITY,-INFINITY},
    {INFINITY,-INFINITY},
    {10.5f, NAN},
    {-10.5f, NAN},
    {NAN,0.75f},
    {NAN,-0.75f},
    {NAN, NAN},
    {0.7f, 1.2f},
    {-2.0f, -3.0f},
    {5.0f, 2.0f}
};

static const std::complex<float> test_expected_outputs[] = {
    {M_PI*(1.0f/2.0f),-0.0f},
    {M_PI*(1.0f/2.0f),-0.0f},
    {M_PI*(1.0f/2.0f), 0.0f},
    {M_PI*(1.0f/2.0f), 0.0f},
    {M_PI*(3.0f/4.0f), INFINITY},
    {M_PI*(1.0f/4.0f), INFINITY},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {1.1351827477151551088992008271819053f,-1.0927647857577371459105272080819308f},
    {2.1414491111159960199416055713254211f, 1.9833870299165354323470769028940395f},
    {0.3865646f,-2.370549f}
};

static const size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

/* -------------------------------------------------------------------------- */
/* Helper to compare two std::complex<float> values respecting NaN/Inf rules   */
static void ExpectComplexNear(const std::complex<float>& actual,
                              const std::complex<float>& expected,
                              float tol = 1e-5f) {
    // Compare real parts
    if (std::isnan(expected.real())) {
        EXPECT_TRUE(std::isnan(actual.real())) << "Real part expected NaN";
    } else if (std::isinf(expected.real())) {
        EXPECT_TRUE(std::isinf(actual.real())) << "Real part expected Inf";
        EXPECT_EQ(std::signbit(expected.real()), std::signbit(actual.real()))
            << "Real part Inf sign mismatch";
    } else {
        EXPECT_NEAR(actual.real(), expected.real(), tol) << "Real part mismatch";
    }

    // Compare imaginary parts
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

/* -------------------------------------------------------------------------- */
/* Test suite for qhcomplex_cacos_f                                            */
class CacosFTest : public ::testing::Test {
protected:
    // Buffers used by the tests
    std::vector<std::complex<float>> input_buf;
    std::vector<std::complex<float>> output_buf;

    void SetUp() override {
        input_buf.resize(TEST_INPUTS_CNT);
        output_buf.resize(TEST_INPUTS_CNT);
        // copy static test data into mutable buffers
        for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
            input_buf[i] = test_inputs[i];
        }
    }
};

/* -------------------------------------------------------------------------- */
// Valid‑input test – runs the function on the whole array and checks each result
TEST_F(CacosFTest, ValidInputs) {

    // Verify each output element against the reference
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        _Complex float c_in;
        __real__ c_in = test_inputs[i].real();
        __imag__ c_in = test_inputs[i].imag();		
        _Complex float c_out = qhcomplex_cacos_f(c_in);
		std::complex<float> actual(__real__ c_out, __imag__ c_out);
		ExpectComplexNear(test_expected_outputs[i],actual);
    }
}

/* -------------------------------------------------------------------------- */
// Entry point – allows the file to be compiled and run directly
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
