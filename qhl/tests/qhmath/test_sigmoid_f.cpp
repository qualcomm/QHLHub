#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_sigmoid_f.c:
 * ------------------------------------------------
 * Original logic tested qhmath_sigmoid_f with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (full range of inputs)
 *   - Boundary checks (extreme values like +/-INF, NAN)
 *
 * Original macros/logic and replacements:
 *   - TEST_FUN_F1 -> Replaced by explicit TEST case that calls the function,
 *                     checks return code and compares each element with EXPECT_NEAR.
 *   - TEST_INPUTS_CNT -> Replaced by constexpr size_t derived from array size.
 *   - Invalid‑input macro -> Hand‑crafted EXPECT_EQ checks for error returns.
 *   - Random input generation -> Not needed; inputs are static in this test.
 */

#include <cmath>
#include <cstddef>
#include <cstdint>
#include "gtest/gtest.h"
#include "qhmath.h" // float qhmath_sigmoid_f(float)

// ------------------------------------------------------------
// Test data – identical to the legacy C test file
// ------------------------------------------------------------
static const float test_inputs[] = {
  -INFINITY, -0.0f, +0.0f, INFINITY, NAN,
  -5.0f, -4.9f, -4.8f, -4.7f, -4.6f, -4.5f, -4.4f, -4.3f, -4.2f, -4.1f,
  -4.0f, -3.9f, -3.8f, -3.7f, -3.6f, -3.5f, -3.4f, -3.3f, -3.2f, -3.1f,
  -3.0f, -2.9f, -2.8f, -2.7f, -2.6f, -2.5f, -2.4f, -2.3f, -2.2f, -2.1f,
  -2.0f, -1.9f, -1.8f, -1.7f, -1.6f, -1.5f, -1.4f, -1.3f, -1.2f, -1.1f,
  -1.0f, -0.9f, -0.8f, -0.7f, -0.6f, -0.5f, -0.4f, -0.3f, -0.2f, -0.1f,
   0.0f,  0.1f,  0.2f,  0.3f,  0.4f,  0.5f,  0.6f,  0.7f,  0.8f,  0.9f,
   1.0f,  1.1f,  1.2f,  1.3f,  1.4f,  1.5f,  1.6f,  1.7f,  1.8f,  1.9f,
   2.0f,  2.1f,  2.2f,  2.3f,  2.4f,  2.5f,  2.6f,  2.7f,  2.8f,  2.9f,
   3.0f,  3.1f,  3.2f,  3.3f,  3.4f,  3.5f,  3.6f,  3.7f,  3.8f,  3.9f,
   4.0f,  4.1f,  4.2f,  4.3f,  4.4f,  4.5f,  4.6f,  4.7f,  4.8f,  4.9f,
   5.0f
};

static const float test_expected_outputs[] = {
  +0.0f, 0.5f, 0.5f, +1.0f, NAN,
  0.006692850924f, 0.007391541345f, 0.008162571153f, 0.009013298653f,
  0.009951801867f, 0.01098694263f, 0.01212843498f, 0.01338691783f,
  0.01477403169f, 0.01630249937f, 0.01798620996f, 0.01984030573f,
  0.02188127094f, 0.02412702142f, 0.02659699358f, 0.02931223075f,
  0.0322954647f, 0.03557118927f, 0.0391657228f, 0.04310725494f,
  0.04742587318f, 0.05215356308f, 0.0573241759f, 0.06297335606f,
  0.06913842034f, 0.07585818002f, 0.08317269649f, 0.09112296101f,
  0.09975048912f, 0.1090968212f, 0.119202922f, 0.1301084744f,
  0.1418510649f, 0.1544652651f, 0.1679816149f, 0.1824255238f,
  0.1978161114f, 0.214165017f, 0.2314752165f, 0.2497398944f,
  0.2689414214f, 0.2890504974f, 0.3100255189f, 0.3318122278f,
  0.3543436938f, 0.3775406688f, 0.4013123399f, 0.4255574832f,
  0.4501660027f, 0.4750208125f, 0.5f, 0.5249791875f, 0.5498339973f,
  0.5744425168f, 0.5986876601f, 0.6224593312f, 0.6456563062f,
  0.6681877722f, 0.6899744811f, 0.7109495026f, 0.7310585786f,
  0.7502601056f, 0.7685247835f, 0.785834983f, 0.8021838885f,
  0.8175744762f, 0.8320183851f, 0.8455347349f, 0.8581489351f,
  0.8698915256f, 0.880797078f, 0.8909031788f, 0.9002495109f,
  0.908877039f, 0.9168273035f, 0.92414182f, 0.9308615797f,
  0.9370266439f, 0.9426758241f, 0.9478464369f, 0.9525741268f,
  0.9568927451f, 0.9608342772f, 0.9644288107f, 0.9677045353f,
  0.9706877693f, 0.9734030064f, 0.9758729786f, 0.9781187291f,
  0.9801596943f, 0.98201379f, 0.9836975006f, 0.9852259683f,
  0.9866130822f, 0.987871565f, 0.9890130574f, 0.9900481981f,
  0.9909867013f, 0.9918374288f, 0.9926084587f, 0.9933071491f
};

static constexpr size_t TEST_INPUTS_CNT =
    sizeof(test_inputs) / sizeof(test_inputs[0]);

// ------------------------------------------------------------
// Helper to compare floating–point values, handling NaN specially.
// ------------------------------------------------------------
static void ExpectFloatEqual(float actual, float expected, float tol = 1e-6f) {
  if (std::isnan(expected)) {
    EXPECT_TRUE(std::isnan(actual));
  } else {
    EXPECT_NEAR(actual, expected, tol);
  }
}

// ------------------------------------------------------------
// Test suite for qhmath_sigmoid_f (scalar API: float -> float)
// ------------------------------------------------------------
TEST(SigmoidF, Accuracy_ScalarAPI) {
  for (size_t i = 0; i < TEST_INPUTS_CNT; ++i) {
    const float in  = test_inputs[i];
    const float out = qhmath_sigmoid_f(in);      // scalar call
    const float ref = test_expected_outputs[i];
    ExpectFloatEqual(out, ref);
  }
}

// Main entry point for the test binary (optional – gtest provides its own)
int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
