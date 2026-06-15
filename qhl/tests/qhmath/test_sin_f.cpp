#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_sin_f.c:
 * -------------------------------------------------
 * Original logic tested qhmath_sin_f with:
 *   - Positive cases (valid inputs)
 *   - Typical flow (various ranges, special values)
 *   - Boundary checks (±0, ±∞, NaN, large magnitude)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by a GTest case that iterates over the
 *                    input array, calls qhmath_sin_f, and checks the
 *                    result against the reference array.
 *   - NaN handling -> Replaced by std::isnan checks with EXPECT_TRUE.
 *   - Exact floating‑point comparison -> Replaced by EXPECT_FLOAT_EQ
 *                                        (or EXPECT_NEAR when appropriate).
 */

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "gtest/gtest.h"
#include "qhmath.h"

// ---------------------------------------------------------------------------
// Test data (mirrors the original C arrays)
// ---------------------------------------------------------------------------
static const std::vector<float> kTestInputs = {
    -0.0f,
    +0.0f,
    -INFINITY,
    +INFINITY,
    NAN,
    static_cast<float>(M_PI),
    static_cast<float>(-M_PI),
    static_cast<float>(M_PI_2),
    static_cast<float>(-M_PI_2),
    static_cast<float>(M_PI_4),
    static_cast<float>(-M_PI_4),
    5000000.0f,
    18.1f,
};

static const std::vector<float> kExpectedOutputs = {
    -0.0f,
    +0.0f,
    NAN,
    NAN,
    NAN,
    0.0f,
    0.0f,
    1.0f,
    -1.0f,
    static_cast<float>(M_SQRT1_2),
    static_cast<float>(-M_SQRT1_2),
    -0.9765424686570829f,
    -0.6813137655555010f,
};

// ---------------------------------------------------------------------------
// Helper to compare a result with the expected value, handling NaN correctly
// ---------------------------------------------------------------------------

static void ExpectEqualOrNaN(float result, float expected) {
  if (std::isnan(expected)) {
    EXPECT_TRUE(std::isnan(result)) << "Expected NaN, got " << result;
  } else {
    // Use a tight epsilon for finite values (float math + range reduction).
    // This covers expected == 0.0f and irrational results (e.g., sin(π/4)).
    const float kEps = 1e-6f;
    EXPECT_NEAR(result, expected, kEps)
      << "Expected " << expected << ", got " << result;
  }
}


// ---------------------------------------------------------------------------
// Test suite for qhmath_sin_f
// ---------------------------------------------------------------------------
TEST(QhmathSinF, ValidInputs) {
    ASSERT_EQ(kTestInputs.size(), kExpectedOutputs.size())
        << "Input and expected output vectors must have the same length";

    for (size_t i = 0; i < kTestInputs.size(); ++i) {
        float input  = kTestInputs[i];
        float expect = kExpectedOutputs[i];
        float result = qhmath_sin_f(input);
        ExpectEqualOrNaN(result, expect);
    }
}

// ---------------------------------------------------------------------------
// Entry point for standalone execution (optional – GTest provides its own)
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
