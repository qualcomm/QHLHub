#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_conj_f.c:
 * ------------------------------------------------
 * Original logic tested qhcomplex_conj_f with:
 *   - Various complex values (normal, NaN, Inf, signed zeros)
 *   - Invalid inputs: NULL pointers, zero size, etc.
 *
 * The current C API, per qhcomplex.h, is scalar:
 *
 *   float complex qhcomplex_conj_f(float complex z);
 *
 * So this C++ test:
 *   - Uses std::complex<float> for test data & comparisons
 *   - Converts to/from C99 _Complex float only at the API boundary
 *   - Drops pointer/length invalid‑input tests (they no longer apply)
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
// Helper to compare two std::complex<float> values respecting NaN/Inf semantics
// ---------------------------------------------------------------------------
static void ExpectComplexEqual(const std::complex<float>& got,
                               const std::complex<float>& expected,
                               const char* msg = nullptr) {
    // Real part
    if (std::isnan(expected.real())) {
        EXPECT_TRUE(std::isnan(got.real()))
            << (msg ? msg : "") << " (real part)";
    } else if (std::isinf(expected.real())) {
        EXPECT_TRUE(std::isinf(got.real()))
            << (msg ? msg : "") << " (real part)";
        EXPECT_EQ(std::signbit(expected.real()), std::signbit(got.real()))
            << (msg ? msg : "") << " (real sign)";
    } else {
        EXPECT_FLOAT_EQ(got.real(), expected.real())
            << (msg ? msg : "") << " (real part)";
    }

    // Imaginary part
    if (std::isnan(expected.imag())) {
        EXPECT_TRUE(std::isnan(got.imag()))
            << (msg ? msg : "") << " (imag part)";
    } else if (std::isinf(expected.imag())) {
        EXPECT_TRUE(std::isinf(got.imag()))
            << (msg ? msg : "") << " (imag part)";
        EXPECT_EQ(std::signbit(expected.imag()), std::signbit(got.imag()))
            << (msg ? msg : "") << " (imag sign)";
    } else {
        EXPECT_FLOAT_EQ(got.imag(), expected.imag())
            << (msg ? msg : "") << " (imag part)";
    }
}

// ---------------------------------------------------------------------------
// Test data (mirrors the original C arrays)
// ---------------------------------------------------------------------------
static const std::vector<std::complex<float>> kTestInputs = {
    {  0.0f,      0.0f      },
    {  0.0f,     -0.0f      },
    { -0.0f,      0.0f      },
    { -0.0f,     -0.0f      },
    {  1.0f,      1.0f      },
    {  1.0f,     -1.0f      },
    { -1.0f,      1.0f      },
    { -1.0f,     -1.0f      },
    {  NAN,       NAN       },
    {  NAN,      -NAN       },
    { -NAN,       NAN       },
    { -NAN,      -NAN       },
    {  INFINITY,  1.0f      },
    {  INFINITY, -1.0f      },
    { -INFINITY,  1.0f      },
    { -INFINITY, -1.0f      },
    {  1.0f,      INFINITY  },
    {  1.0f,     -INFINITY  },
    { -1.0f,      INFINITY  },
    { -1.0f,     -INFINITY  }
};

static const std::vector<std::complex<float>> kExpectedOutputs = {
    {  0.0f,     -0.0f      },
    {  0.0f,      0.0f      },
    { -0.0f,     -0.0f      },
    { -0.0f,      0.0f      },
    {  1.0f,     -1.0f      },
    {  1.0f,      1.0f      },
    { -1.0f,     -1.0f      },
    { -1.0f,      1.0f      },
    {  NAN,      -NAN       },
    {  NAN,       NAN       },
    { -NAN,      -NAN       },
    { -NAN,       NAN       },
    {  INFINITY, -1.0f      },
    {  INFINITY,  1.0f      },
    { -INFINITY, -1.0f      },
    { -INFINITY,  1.0f      },
    {  1.0f,     -INFINITY  },
    {  1.0f,      INFINITY  },
    { -1.0f,     -INFINITY  },
    { -1.0f,      INFINITY  }
};

// ---------------------------------------------------------------------------
// Test fixture
// ---------------------------------------------------------------------------
class ConjFTest : public ::testing::Test {
protected:
    void SetUp() override {
        inputs_   = kTestInputs;
        expected_ = kExpectedOutputs;
        outputs_.resize(inputs_.size());
    }

    // Helper to invoke the scalar function under test for all elements
    void RunConj() {
        for (size_t i = 0; i < inputs_.size(); ++i) {
            const std::complex<float>& in = inputs_[i];

            // Build C99 complex value from std::complex<float>
            _Complex float c_in;
            __real__ c_in = in.real();
            __imag__ c_in = in.imag();

            // Call scalar API:
            //   float complex qhcomplex_conj_f(float complex z);
            _Complex float c_out = qhcomplex_conj_f(c_in);

            // Convert result back to std::complex<float>
            float out_re = __real__ c_out;
            float out_im = __imag__ c_out;
            outputs_[i] = std::complex<float>(out_re, out_im);
        }
    }

    std::vector<std::complex<float>> inputs_;
    std::vector<std::complex<float>> expected_;
    std::vector<std::complex<float>> outputs_;
};

// ---------------------------------------------------------------------------
// Valid‑input tests (covers normal, NaN, Inf and signed‑zero cases)
// ---------------------------------------------------------------------------
TEST_F(ConjFTest, ValidInputs) {
    ASSERT_EQ(inputs_.size(), expected_.size());

    RunConj();

    for (size_t i = 0; i < inputs_.size(); ++i) {
        ExpectComplexEqual(outputs_[i], expected_[i],
                           ("Mismatch at index " + std::to_string(i)).c_str());
    }
}

// ---------------------------------------------------------------------------
// No invalid‑pointer tests
// ---------------------------------------------------------------------------
// The current qhcomplex_conj_f API is scalar and does not take pointers or a
// length, and does not return an error code. So the original NULL‑pointer and
// zero‑size invalid‑input tests no longer apply here.

// ---------------------------------------------------------------------------
// Entry point for standalone execution
// ---------------------------------------------------------------------------
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
