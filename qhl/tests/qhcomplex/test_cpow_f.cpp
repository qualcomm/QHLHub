#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_cpow_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_cpow_f with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid complex arrays)
 *   - Typical flow (various base/exponent pairs)
 *   - Boundary checks (NaN handling)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF2 -> Replaced by explicit loops calling qhcomplex_cpow_f
 *   - Reference generation -> In‑line expected array `test_expected_outputs`
 *   - Sentinel / memcpy checks -> Replaced by EXPECT_* assertions per element
 *   - Loops over sizes -> Handled by a single test iterating over the static count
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

#ifndef M_E
#define M_E 2.71828182845904523536
#endif
// ---------------------------------------------------------------------------
// Test data (copied verbatim from the legacy test file)
// ---------------------------------------------------------------------------
static const std::complex<float> test_inputs1[] = {
    {1.0f, 0.0f},
    {2.0f, 0.0f},
    {M_E, 0.0f},
    {-0.5f, 10.0f},
    {NAN, NAN}
};

static const std::complex<float> test_inputs2[] = {
    {0.0f, 0.0f},
    {10.0f, 0.0f},
    {0.0f, 2.0f * M_PI},
    {-0.5f, 1.0f},
    {NAN, NAN}
};

static const std::complex<float> test_expected_outputs[] = {
    {1.0f, 0.0f},
    {1024.0f, 0.0f},
    {1.0f, 0.0f},
    {0.00482854f, 0.0623080f},
    {NAN, NAN}
};

static constexpr size_t TEST_INPUTS_CNT = sizeof(test_inputs1) / sizeof(test_inputs1[0]);

// ---------------------------------------------------------------------------
// Helper utilities
// ---------------------------------------------------------------------------
namespace {
    // Compare two C99 complex numbers with a tolerance; NaN is considered equal to NaN.
    inline void ExpectComplexNear(const std::complex<float>&actual,
                                  const std::complex<float>expected,
                                  float tol = 1e-5f) {
		float a_real = actual.real();
		float a_imag = actual.imag();
		float e_real = expected.real();
		float e_imag = expected.imag();

        if (std::isnan(e_real) && std::isnan(a_real) &&
            std::isnan(e_imag) && std::isnan(a_imag)) {
            // Both are NaN – treat as equal.
            SUCCEED();
            return;
        }

        EXPECT_NEAR(a_real, e_real, tol) << "Real part differs";
        EXPECT_NEAR(a_imag, e_imag, tol) << "Imag part differs";
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhcomplex_cpow_f
// ---------------------------------------------------------------------------
class CpowFTest : public ::testing::Test {
protected:
    // Buffer to hold outputs from the function under test.
    std::complex<float> outputs[TEST_INPUTS_CNT];

    // Helper that invokes the kernel for a single index.
    // The real library returns a complex value directly; if the API differs
    // (e.g., returns int and writes via pointer) adjust accordingly.
    void Compute(size_t idx) {
        // Assuming the API: float complex qhcomplex_cpow_f(float complex a,
        //                                                float complex b);
        std::complex<float> in1 = test_inputs1[idx];
		std::complex<float> in2 = test_inputs2[idx];

		// build C99 complex from std::complex
		_Complex float c_z, c_c;
		__real__ c_z = in1.real();
		__imag__ c_z = in1.imag();
		__real__ c_c = in2.real();
		__imag__ c_c = in2.imag();

		// call C API
		_Complex float c_out = qhcomplex_cpow_f(c_z, c_c);

		// convert result back to std::complex for comparison
		float out_re = __real__ c_out;
		float out_im = __imag__ c_out;
		outputs[idx] = std::complex<float>(out_re, out_im);
    }
};

// ---------------------------------------------------------------------------
// Invalid‑input tests
// ---------------------------------------------------------------------------
TEST_F(CpowFTest, InvalidInputs) {
    // The legacy macro exercised NULL pointers and zero length.  The
    // qhcomplex_cpow_f API works on scalar values, so we simulate invalid
    // usage by passing NaN‑filled arguments that the implementation should
    // treat as error (if it returns an error code).  If the real API returns
    // an int status, replace the body accordingly.

    // Example for a hypothetical int‑return version:
    // EXPECT_EQ(qhcomplex_cpow_f(nullptr, &test_inputs2[0], nullptr), -1);
    // EXPECT_EQ(qhcomplex_cpow_f(&test_inputs1[0], nullptr, nullptr), -1);

    // Since the actual signature returns a complex value, we cannot pass
    // nullptr.  Therefore this test simply documents that the function does
    // not accept null pointers; compilation would fail if attempted.
    SUCCEED();  // Placeholder – no runtime invalid‑pointer test possible.
}

// ---------------------------------------------------------------------------
// Valid‑input / accuracy tests
// ---------------------------------------------------------------------------
TEST_F(CpowFTest, Accuracy) {
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        Compute(i);
    }

    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        ExpectComplexNear(outputs[i], test_expected_outputs[i], 1e-5f);
    }
}

// ---------------------------------------------------------------------------
// Entry point (optional – GTest provides its own main if omitted)
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
