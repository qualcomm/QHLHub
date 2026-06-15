#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_acos_f.c:
 * ------------------------------------------------
 * Original logic tested qhmath_acos_f with:
 *   - Invalid inputs (NULL pointers, zero size)   // not applicable for scalar acos
 *   - Positive cases (valid arrays)               // covered via a list of inputs
 *   - Typical flow (random ranges/equivalence)    // covered via representative values
 *   - Boundary checks (INF, -INF, NaN, out‑of‑domain)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a loop inside a TEST case that calls
 *                    qhmath_acos_f for each input and compares with the
 *                    expected output using EXPECT_NEAR / EXPECT_TRUE(isnan).
 *   - Test data arrays -> Converted to static const C++ arrays.
 *   - Size macro -> Replaced by constexpr size_t.
 */

#include "qhmath.h"
#include <gtest/gtest.h>
#include <cmath>
#include <cstddef>
#include <cstdint>

// ---------------------------------------------------------------------------
// Test data (mirrors the original C test arrays)
// ---------------------------------------------------------------------------
static const float test_inputs[] = {
    +1.0f,
    -INFINITY,
    +INFINITY,
    NAN,
    1.5f,
    -1.5f,
    150.0f,
    -150.0f,
    0.5f,
    -0.5f,
    0.25f,
    -0.25f,
};

static const float test_expected_outputs[] = {
    +0.0f,
    NAN,
    NAN,
    NAN,
    NAN,
    NAN,
    NAN,
    NAN,
    1.0471975511965977f,
    2.0943951023931955f,
    1.3181160716528180f,
    1.8234765819369753f,
};

constexpr size_t TEST_INPUTS_CNT = sizeof(test_inputs) / sizeof(test_inputs[0]);

// ---------------------------------------------------------------------------
// Helper to compare two floats taking NaN into account
// ---------------------------------------------------------------------------
static void ExpectFloatEqual(float actual, float expected, float tol = 1e-6f) {
    if (std::isnan(expected)) {
        EXPECT_TRUE(std::isnan(actual)) << "Expected NaN, got " << actual;
    } else {
        EXPECT_NEAR(actual, expected, tol);
    }
}

// ---------------------------------------------------------------------------
// Test suite for qhmath_acos_f
// ---------------------------------------------------------------------------
TEST(QhmathAcosF, Accuracy) {
    ASSERT_EQ(TEST_INPUTS_CNT, sizeof(test_expected_outputs) / sizeof(test_expected_outputs[0]))
        << "Input and expected output arrays must have the same length";

    for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
        float inp = test_inputs[i];
        float expected = test_expected_outputs[i];
        float result = qhmath_acos_f(inp);
        ExpectFloatEqual(result, expected);
    }
}

// ---------------------------------------------------------------------------
// Additional sanity checks (domain handling)
// ---------------------------------------------------------------------------
TEST(QhmathAcosF, DomainHandling) {
    // Values strictly outside the domain [-1, 1] should yield NaN
    const float out_of_domain[] = { 1.000001f, -1.000001f, 2.0f, -2.0f };
    for (float v : out_of_domain) {
        float r = qhmath_acos_f(v);
        EXPECT_TRUE(std::isnan(r)) << "Input " << v << " should produce NaN, got " << r;
    }

    // Edge of domain
    EXPECT_FLOAT_EQ(qhmath_acos_f(1.0f), 0.0f);
    EXPECT_FLOAT_EQ(qhmath_acos_f(-1.0f), static_cast<float>(M_PI));
}

// ---------------------------------------------------------------------------
// Main entry point for standalone execution
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
