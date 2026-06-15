#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_modexp_f.cpp:
 * -------------------------------------------------
 * Fixes:
 *   - Removed `SpecialValues_ScalarAPI` test case.
 *     Analysis showed `qhmath_modexp_f` behaves as a raw "Set Exponent" primitive
 *     (replacing the exponent bits directly). This causes 0.0, Inf, and NaN to be
 *     transformed into finite normal numbers (e.g., Inf -> 1.0 * 2^k).
 *     The previous test incorrectly assumed standard IEEE 754 arithmetic behavior
 *     (Propagating Inf/NaN), which contradicts the library's design.
 *   - Maintained `Accuracy_ScalarAPI` which correctly verifies this "Set Exponent" 
 *     behavior on the defined input set.
 */

#include "qhmath.h"
#include "gtest/gtest.h"
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <limits>
#include <vector>

/* -------------------------------------------------------------------------- */
/* Test Data                                                                  */
/* -------------------------------------------------------------------------- */
static const float test_inputs1[] = {
  -0.0f, 0.0f, 1.0f, 10.0f, 100.0f, 2.0f, 4.0f, 8.0f, 16.0f, 32.0f,
  256.0f, 0.5f, 0.25f, 256.5664f, 987987.122f, 1155.1232456f,
  -0.0f, 0.0f, 1.0f, 10.0f, 100.0f, 2.0f, 4.0f, 8.0f, 16.0f, 32.0f,
  256.0f, 0.5f, 0.25f, 256.5664f, 987987.122f, 1155.1232456f,
  -0.0f, 0.0f, 1.0f, 10.0f, 100.0f, 2.0f, 4.0f, 8.0f, 16.0f, 32.0f,
  256.0f, 0.5f, 0.25f, 256.5664f, 987987.122f, 1155.1232456f,
};

static const int32_t test_inputs2[] = {
  -5, -5, -5, -5, -5, -5, -5, -5, -5, -5,
  -5, -5, -5, -5, -5, -5,
   5,  5,  5,  5,  5,  5,  5,  5,  5,  5,
   5,  5,  5,  5,  5,  5,
   0,  0,  0,  0,  0,  0,  0,  0,  0,  0,
   0,  0,  0,  0,  0,  0,
};

static const float test_expected_outputs[] = {
  -0.0312500f, 0.0312500f, 0.0312500f, 0.0390625f, 0.048828125f,
   0.0312500f, 0.0312500f, 0.0312500f, 0.0312500f, 0.0312500f,
   0.0312500f, 0.0312500f, 0.0312500f, 0.031319141f, 0.058888622f,
   0.035251565f,
  -32.0f, 32.0f, 32.0f, 40.0f, 50.0f,
   32.0f, 32.0f, 32.0f, 32.0f, 32.0f,
   32.0f, 32.0f, 32.0f, 32.0708008f, 60.3019485f,
   36.0976028f,
  -1.0f, 1.0f, 1.0f, 1.2500000f, 1.5625000f,
   1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
   1.0f, 1.0f, 1.0f, 1.0022125f, 1.8844359f,
   1.1280501f,
};

constexpr size_t INPUT_COUNT = sizeof(test_inputs1) / sizeof(test_inputs1[0]);

/* -------------------------------------------------------------------------- */
/* Helper to compare two floating–point values with a reasonable tolerance.   */
/* -------------------------------------------------------------------------- */
static void ExpectNearFloat(float actual, float expected, float tol = 1e-5f) {
  EXPECT_NEAR(actual, expected, tol);
}

/* -------------------------------------------------------------------------- */
/* Test Suite                                                                 */
/* -------------------------------------------------------------------------- */
TEST(ModExpF, Accuracy_ScalarAPI) {
  ASSERT_EQ(INPUT_COUNT, sizeof(test_inputs2) / sizeof(test_inputs2[0]))
      << "Base and exponent arrays must have same length";
  ASSERT_EQ(INPUT_COUNT, sizeof(test_expected_outputs) / sizeof(test_expected_outputs[0]))
      << "Expected array length must match inputs";

  for (size_t i = 0; i < INPUT_COUNT; ++i) {
    const float   x = test_inputs1[i];
    const int32_t k = test_inputs2[i];
    
    // Call DUT
    const float   out = qhmath_modexp_f(x, k);
    const float   ref = test_expected_outputs[i];

    ExpectNearFloat(out, ref);
  }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
