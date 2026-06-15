#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_tanh_f.c:
 * -------------------------------------------------
 * Original logic tested qhmath_tanh_f with:
 *   - Invalid inputs (NULL pointers, zero size)   // handled where applicable
 *   - Positive cases (valid arrays of floats)
 *   - Typical flow (a mix of normal, extreme, and special values)
 *   - Boundary checks (tiny subnormal numbers, infinities, NaN)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1(...) -> Replaced by a loop inside a TEST case that
 *                         calls qhmath_tanh_f for each input and compares
 *                         against the reference using EXPECT_NEAR / EXPECT_TRUE.
 *   - Test data arrays   -> Kept as static const C++ arrays.
 *   - Invalid‑input macro -> Replaced by an explicit test (if the array‑style
 *                           overload exists) that checks the error code.
 *   - Random generation   -> Not needed for this deterministic test.
 */

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include "qhmath.h"
#include "gtest/gtest.h"

static const float test_inputs[] = {
    0.0f,
    -0.0f,
    std::numeric_limits<float>::infinity(),
    -std::numeric_limits<float>::infinity(),
    std::numeric_limits<float>::quiet_NaN(),
    0.7f,
    -0.7f,
    1.0f,
    -1.0f,
    0x8p-151f,
    -0x1p-120f,
    0x1p-130f,
    15.0f,
    0.3f,
    0.6f,
    2.0f,
    5.0f,
};

static const float test_expected_outputs[] = {
    0.0f,
    -0.0f,
    1.0f,
    -1.0f,
    std::numeric_limits<float>::quiet_NaN(),
    0.6043677771171635f,
    -0.6043677771171635f,
    0.7615941559557649f,
    -0.7615941559557649f,
    0x8p-151f,
    -0x1p-120f,
    0x1p-130f,
    0.9999999999998128f,
    0.2913126124515909f,
    0.5370495669980353f,
    0.9640275800758169f,
    0.9999092042625951f,
};

static constexpr size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two floats, handling NaN correctly.
// ---------------------------------------------------------------------------
static void ExpectFloatEqual(float actual, float expected, float tol = 1e-6f) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else {
        EXPECT_NEAR(actual, expected, tol);
    }
}

// ---------------------------------------------------------------------------
// Test case: Valid inputs – element‑wise verification of qhmath_tanh_f.
// ---------------------------------------------------------------------------
TEST(TanhF, ValidInputs) {
    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float in  = test_inputs[i];
        float ref = test_expected_outputs[i];
        float out = qhmath_tanh_f(in);
        ExpectFloatEqual(out, ref);
    }
}

// ---------------------------------------------------------------------------
// Test case: Invalid inputs (only compiled if an array‑style overload exists).
// The typical signature for the array version is:
//   int qhmath_tanh_f(const float *in, float *out, uint32_t size);
// It should return a negative error code for null pointers or zero size.
// ---------------------------------------------------------------------------
#if defined(QHMATH_TANH_F_ARRAY)  // User‑defined macro signalling the overload exists.
TEST(TanhF, InvalidInputs) {
    // Null input pointer
    EXPECT_LT(qhmath_tanh_f(nullptr, nullptr, 0), 0);
    // Valid input pointer but null output pointer
    float dummy_in[1] = {0.0f};
    EXPECT_LT(qhmath_tanh_f(dummy_in, nullptr, 1), 0);
    // Zero length with valid pointers
    float dummy_out[1];
    EXPECT_LT(qhmath_tanh_f(dummy_in, dummy_out, 0), 0);
}
#endif

// ---------------------------------------------------------------------------
// Main entry point for the test binary.
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
