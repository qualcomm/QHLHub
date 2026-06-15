#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_cabs_f.c:
 * -------------------------------------------------
 * Original logic tested qhcomplex_cabs_f with:
 *   - Invalid inputs (NULL pointers, zero size)   // not applicable for scalar API
 *   - Positive cases (valid complex numbers)
 *   - Typical flow (random ranges/equivalence)   // covered by diverse test vectors
 *   - Boundary checks (INF, -INF, NaN)
 *
 * Original macros/logic and replacements:
 *   - TEST_CMPLX_FUN_F1 -> Replaced by explicit loop inside TEST case
 *   - Reference generation -> Inlined expected array
 *   - Sentinel checks -> Handled via EXPECT_TRUE(isnan/inf) where appropriate
 *   - Loops over sizes -> Single loop over static test vector (covers all cases)
 */

#include <gtest/gtest.h>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <complex.h>   // provides float complex type
#include "qhcomplex.h" // declaration of qhcomplex_cabs_f

// ---------------------------------------------------------------------------
// Test data (mirrored from legacy test_cabs_f.c)
// ---------------------------------------------------------------------------
static const float complex test_inputs[] = {
    {  3.0000000f,  4.0000000f },
    { -3.0000000f,  4.0000000f },
    {  4.0000000f,  3.0000000f },
    {  4.0000000f, -3.0000000f },
    { -3.0000000f, -4.0000000f },
    { -8.0668488f,  4.5356627f },
    {  4.3452396f, -8.8879910f },
    { -8.3814335f, -2.7636073f },
    { -6.5316734f,  4.5675354f },
    {  INFINITY,    0.0000000f },
    { -INFINITY,    0.0000000f },
    {  INFINITY,    NAN       },
    {  INFINITY,   -NAN       },
    { -INFINITY,    NAN       },
    { -INFINITY,   -NAN       },
    {  NAN,         INFINITY  },
    {  NAN,        -INFINITY  },
    { -NAN,         INFINITY  },
    { -NAN,        -INFINITY  },
    {  INFINITY,    INFINITY  },
    { -INFINITY,    INFINITY  },
    {  INFINITY,   -INFINITY  },
    { -INFINITY,   -INFINITY  },
    {  NAN,         0.0000000f },
    {  0.0000000f,  NAN       }
};

static const float test_expected_outputs[] = {
    5.0000000f,
    5.0000000f,
    5.0000000f,
    5.0000000f,
    5.0000000f,
    9.2545280f,
    9.8933048f,
    8.8253021f,
    7.9702659f,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    INFINITY,
    NAN,
    NAN
};

static const std::size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare floating‑point results respecting NaN/Inf semantics
// ---------------------------------------------------------------------------
static void ExpectFloatEqual(float actual, float expected, const char* msg = nullptr) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << (msg ? msg : "") << " expected NaN";
    } else if (std::isinf(expected)) {
        EXPECT_TRUE(std::isinf(actual) && (std::signbit(actual) == std::signbit(expected)))
            << (msg ? msg : "") << " expected " << (std::signbit(expected) ? "-Inf" : "Inf");
    } else {
        // Use a tight tolerance; the legacy test used exact values, so 1e-6 is safe.
        EXPECT_NEAR(actual, expected, 1e-6f) << (msg ? msg : "");
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhcomplex_cabs_f
// ---------------------------------------------------------------------------
TEST(QhcomplexCabsF, ValidInputs) {
    for (std::size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float result = qhcomplex_cabs_f(test_inputs[i]);
        ExpectFloatEqual(result, test_expected_outputs[i],
                          ("Mismatch at index " + std::to_string(i)).c_str());
    }
}

// ---------------------------------------------------------------------------
// (Optional) Invalid‑input test – the scalar API does not accept pointers,
// so we only verify that the function is callable with a valid complex value.
// ---------------------------------------------------------------------------

TEST(QhcomplexCabsF, CallableWithValidComplexValue) {
    // Valid complex initialization for C99 complex:
    float complex dummy = 0.0f + 0.0f * I;

    float r = qhcomplex_cabs_f(dummy);
    EXPECT_FLOAT_EQ(r, 0.0f);  // |0 + 0i| == 0
}


// ---------------------------------------------------------------------------
// Entry point for standalone execution
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
