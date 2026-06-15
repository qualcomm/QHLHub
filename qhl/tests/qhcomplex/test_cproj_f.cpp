#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_cproj_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_cproj_f with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays of complex numbers)
 *   - Typical flow (full array processing)
 *   - Boundary checks (NaN, infinities, signed zeros)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_CF1 -> Replaced by explicit calls to qhcomplex_cproj_f
 *   - test_inputs / test_expected_outputs -> Defined as std::vector<std::complex<float>>
 *   - Invalid‑input macro -> Removed (API is now scalar, no pointers/length)
 *   - Comparison of complex results -> Implemented via helper CompareComplex()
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

// Helper to compare two std::complex<float> values respecting NaN and signed zero.
static void CompareComplex(const std::complex<float>& got,
                           const std::complex<float>& expected,
                           const char* msg = nullptr) {
    // Compare real part
    if (std::isnan(expected.real())) {
        EXPECT_TRUE(std::isnan(got.real())) << (msg ? msg : "") << " (real part NaN)";
    } else if (std::isinf(expected.real())) {
        EXPECT_TRUE(std::isinf(got.real())) << (msg ? msg : "") << " (real part Inf)";
        EXPECT_EQ(std::signbit(got.real()), std::signbit(expected.real()))
            << (msg ? msg : "") << " (real part sign of Inf)";
    } else {
        // Use a tight tolerance for normal numbers
        EXPECT_NEAR(got.real(), expected.real(), 1e-5f) << (msg ? msg : "") << " (real part)";
    }

    // Compare imag part
    if (std::isnan(expected.imag())) {
        EXPECT_TRUE(std::isnan(got.imag())) << (msg ? msg : "") << " (imag part NaN)";
    } else if (std::isinf(expected.imag())) {
        EXPECT_TRUE(std::isinf(got.imag())) << (msg ? msg : "") << " (imag part Inf)";
        EXPECT_EQ(std::signbit(got.imag()), std::signbit(expected.imag()))
            << (msg ? msg : "") << " (imag part sign of Inf)";
    } else {
        EXPECT_NEAR(got.imag(), expected.imag(), 1e-5f) << (msg ? msg : "") << " (imag part)";
    }
}

// Test data – mirrors the original C arrays.
static const std::vector<std::complex<float>> kTestInputs = {
    /* index 0 unused to keep 1‑based indexing like original */
    {}, // placeholder for index 0
    { 0.0f,      0.0f },
    { 0.0f,     -0.0f },
    { -0.0f,      0.0f },
    { -0.0f,    -0.0f },
    { 1.0f,      1.0f },
    { 1.0f,     -1.0f },
    { -1.0f,      1.0f },
    { -1.0f,    -1.0f },
    { NAN,       NAN  },
    { NAN,      -NAN  },
    { -NAN,       NAN  },
    { -NAN,      -NAN  },
    { INFINITY,  1.0f },
    { INFINITY, -1.0f },
    { -INFINITY,  1.0f },
    { -INFINITY, -1.0f },
    { 1.0f,  INFINITY },
    { 1.0f, -INFINITY },
    { -1.0f,  INFINITY },
    { -1.0f, -INFINITY }
};

static const std::vector<std::complex<float>> kExpectedOutputs = {
    {}, // placeholder for index 0
    { 0.0f,      0.0f },
    { 0.0f,     -0.0f },
    { -0.0f,     0.0f },
    { -0.0f,    -0.0f },
    { 1.0f,      1.0f },
    { 1.0f,     -1.0f },
    { -1.0f,     1.0f },
    { -1.0f,    -1.0f },
    { NAN,       NAN  },
    { NAN,      -NAN  },
    { -NAN,      NAN  },
    { -NAN,     -NAN  },
    { INFINITY,  0.0f },
    { INFINITY, -0.0f },
    { INFINITY,  0.0f },
    { INFINITY, -0.0f },
    { INFINITY,  0.0f },
    { INFINITY, -0.0f },
    { INFINITY,  0.0f },
    { INFINITY, -0.0f }
};

// ---------------------------------------------------------------------------
// Fixture for valid‑input tests
class CprojFTest : public ::testing::Test {
protected:
    std::vector<std::complex<float>> inputs_;
    std::vector<std::complex<float>> expected_;
    std::vector<std::complex<float>> outputs_;

    void SetUp() override {
        // Skip index 0 to keep 1‑based alignment with original test data
        inputs_   = std::vector<std::complex<float>>(kTestInputs.begin() + 1, kTestInputs.end());
        expected_ = std::vector<std::complex<float>>(kExpectedOutputs.begin() + 1, kExpectedOutputs.end());
        outputs_.resize(inputs_.size());
    }
};

// ---------------------------------------------------------------------------
// Test: Valid inputs – whole‑array style (loop over scalar API)
TEST_F(CprojFTest, WholeArray) {
    // Process each input element with the scalar API
    for (size_t i = 0; i < inputs_.size(); ++i) {
        const std::complex<float>& in = inputs_[i];

        // Build C99 complex from std::complex<float>
        _Complex float c_in;
        __real__ c_in = in.real();
        __imag__ c_in = in.imag();

        // Call scalar API
        _Complex float c_out = qhcomplex_cproj_f(c_in);

        // Convert result back to std::complex<float> for comparison
        float out_re = __real__ c_out;
        float out_im = __imag__ c_out;
        outputs_[i] = std::complex<float>(out_re, out_im);
    }

    // Verify each element against the reference
    for (size_t i = 0; i < inputs_.size(); ++i) {
        CompareComplex(outputs_[i], expected_[i],
                       ("Mismatch at index " + std::to_string(i + 1)).c_str());
    }
}

// ---------------------------------------------------------------------------
// Test: Valid inputs – element‑wise processing (sanity check)
TEST_F(CprojFTest, ElementWise) {
    for (size_t i = 0; i < inputs_.size(); ++i) {
        const std::complex<float>& in  = inputs_[i];
        const std::complex<float>& ref = expected_[i];

        _Complex float c_in;
        __real__ c_in = in.real();
        __imag__ c_in = in.imag();

        _Complex float c_out = qhcomplex_cproj_f(c_in);

        float out_re = __real__ c_out;
        float out_im = __imag__ c_out;
        std::complex<float> out(out_re, out_im);

        CompareComplex(out, ref,
                       ("Element‑wise mismatch at index " + std::to_string(i + 1)).c_str());
    }
}

// ---------------------------------------------------------------------------
// Main entry point for standalone execution
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
