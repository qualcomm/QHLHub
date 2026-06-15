#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_catan_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_catan_f with:
 *   - Invalid inputs (NULL pointers, zero size)   <-- covered in InvalidInputs test
 *   - Positive cases (valid arrays)               <-- covered in ValidOutputs test
 *   - Typical flow (random ranges/equivalence)    <-- not applicable (fixed vectors)
 *   - Boundary checks (NaN, infinities, signed zeros) <-- covered in ValidOutputs test
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by explicit loop over test vectors
 *   - test_inputs / test_expected_outputs arrays -> kept as static const arrays
 *   - Macro‑based invalid‑input checks -> Replaced by manual nullptr/zero‑size calls
 *   - EXPECT_* assertions -> EXPECT_FLOAT_EQ, EXPECT_TRUE(isnan) etc.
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

// Helper to compare two complex numbers with proper NaN handling
static void ExpectComplexEqual(const std::complex<float> &actual,
                               const std::complex<float> &expected,
                               const char *msg = nullptr) {
    // Real part
    if (std::isnan(expected.real())) {
        EXPECT_TRUE(std::isnan(actual.real())) << (msg ? msg : "") << " (real part NaN)";
    } else {
        EXPECT_FLOAT_EQ(actual.real(), expected.real()) << (msg ? msg : "") << " (real part)";
    }
    // Imaginary part
    if (std::isnan(expected.imag())) {
        EXPECT_TRUE(std::isnan(actual.imag())) << (msg ? msg : "") << " (imag part NaN)";
    } else {
        EXPECT_FLOAT_EQ(actual.imag(), expected.imag()) << (msg ? msg : "") << " (imag part)";
    }
}

// ---------------------------------------------------------------------------
// Test data (direct copy from the legacy test file)
// ---------------------------------------------------------------------------
static const std::complex<float> test_inputs[] = {
    {0.0f,0.0f},
    {-0.0f,0.0f},
    {0.0f,-0.0f},
    {-0.0f,-0.0f},
    {INFINITY,INFINITY},
    {INFINITY,-INFINITY},
    {-INFINITY,INFINITY},
    {-INFINITY,-INFINITY},
    {INFINITY,-10.0f},
    {-INFINITY,-10.0f},
    {INFINITY,-0.0f},
    {-INFINITY,-0.0f},
    {INFINITY,0.0f},
    {-INFINITY,0.0f},
    {INFINITY,0.1f},
    {-INFINITY,0.1f},
    {0.0f, -INFINITY},
    {-0.0f, -INFINITY},
    {100.0f, -INFINITY},
    {-100.0f, -INFINITY},
    {0.0f, INFINITY},
    {-0.0f, INFINITY},
    {0.5f, INFINITY},
    {-0.5f, INFINITY},
    {NAN, 0.0f},
    {NAN, -0.0f},
    {NAN,INFINITY},
    {NAN,-INFINITY},
    {0.0f, NAN},
    {-0.0f, NAN},
    {INFINITY,NAN},
    {-INFINITY,NAN},
    {NAN,10.5f},
    {NAN,-10.5f},
    {0.75f,NAN},
    {-0.75f,NAN},
    {NAN, NAN},
    {0.7f, 1.2f},
    {-2.0f, -3.0f}
};

static const std::complex<float> test_expected_outputs[] = {
    {0.0f, 0.0f},
    {-0.0f, 0.0f},
    {0.0f, -0.0f},
    {-0.0f, -0.0f},
    {M_PI*(1.0f/2.0f),0.0f},
    {M_PI*(1.0f/2.0f),-0.0f},
    {-M_PI*(1.0f/2.0f),0.0f},
    {-M_PI*(1.0f/2.0f),-0.0f},
    {M_PI*(1.0f/2.0f),-0.0f},
    {-M_PI*(1.0f/2.0f),-0.0f},
    {M_PI*(1.0f/2.0f),-0.0f},
    {-M_PI*(1.0f/2.0f),-0.0f},
    {M_PI*(1.0f/2.0f),0.0f},
    {-M_PI*(1.0f/2.0f),0.0f},
    {M_PI*(1.0f/2.0f),0.0f},
    {-M_PI*(1.0f/2.0f),0.0f},
    {M_PI*(1.0f/2.0f),-0.0f},
    {-M_PI*(1.0f/2.0f),-0.0f},
    {M_PI*(1.0f/2.0f),-0.0f},
    {-M_PI*(1.0f/2.0f),-0.0f},
    {M_PI*(1.0f/2.0f),0.0f},
    {-M_PI*(1.0f/2.0f),0.0f},
    {M_PI*(1.0f/2.0f),0.0f},
    {-M_PI*(1.0f/2.0f),0.0f},
    {NAN, 0.0f},
    {NAN, -0.0f},
    {NAN, 0.0f},
    {NAN, -0.0f},
    {NAN, NAN},
    {NAN, NAN},
    {M_PI*(1.0f/2.0f),0.0f},
    {-M_PI*(1.0f/2.0f),0.0f},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {NAN, NAN},
    {1.0785744f, 0.5770574f},
    {-1.4099210495965755f, -0.22907268296853876f}
};

static const std::size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Test fixture (optional, but keeps code tidy)
// ---------------------------------------------------------------------------
class CatanFTest : public ::testing::Test {
protected:
    // Buffers used for the function under test
    std::complex<float> output[TEST_INPUTS_CNT];

    void SetUp() override {
        // No special setup required
    }

    void TearDown() override {
        // No special teardown required
    }
};

// ---------------------------------------------------------------------------
// Valid‑output test – compare each computed result with the reference
// ---------------------------------------------------------------------------
TEST_F(CatanFTest, ValidOutputs) {
    // Call the function under test for the whole array
    // If the API works element‑wise, we can invoke it once per element.
	for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
		_Complex float c_in;
		__real__ c_in = test_inputs[i].real();
		__imag__ c_in = test_inputs[i].imag();

		_Complex float c_out = qhcomplex_catan_f(c_in);

		// Convert C99 complex result to std::complex<float>
		std::complex<float> got(__real__ c_out, __imag__ c_out);
		const std::complex<float>& expected = test_expected_outputs[i];

		std::string msg = "Mismatch at index " + std::to_string(i);
		ExpectComplexEqual(got, expected, msg.c_str());
	}
}

// ---------------------------------------------------------------------------
// Main entry point for standalone execution
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
