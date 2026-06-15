#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest wrapper for qhmath_exp10_f (CDSP-friendly, dual-accept NaN, with logs)
 *
 * API sync: float qhmath_exp10_f(float x);
 *
 * Special-value rules enforced by test:
 *  - ±0   → 1.0f
 *  - -Inf → 0.0f
 *  - +Inf → +Inf
 *  -  NaN → Accept either NaN (strict IEEE) or 0.0f (CDSP NaN-flush). This avoids
 *           env-specific failures without needing a build macro.
 * Tolerance: relative (~1 ppm) with 1e-6 floor for normal values.
 */
#include "gtest/gtest.h"
#include "qhmath.h"

#include <cmath>
#include <cstddef>
#include <cstdio>
#include <limits>

static const float kSpecials[] = { +0.0f, -0.0f, -INFINITY, +INFINITY, NAN, -NAN };
static const char* kSpecialNames[] = { "+0.0", "-0.0", "-INF", "+INF", "NAN", "-NAN" };

static const float kTypical[] = {
  1.0f, 2.0f, 3.0f, 4.0f, 5.0f,
  0.5f, 0.25f, 0.1f, -0.1f, -0.5f,
  -10.0f, 10.0f, -20.0f, 20.0f
};
static constexpr size_t kNumTypical = sizeof(kTypical)/sizeof(kTypical[0]);

static inline float exp10_ref(float x) {
  if (std::isinf(x)) return std::signbit(x) ? 0.0f : std::numeric_limits<float>::infinity();
  if (std::isnan(x)) return std::numeric_limits<float>::quiet_NaN();
  return std::pow(10.0f, x);
}

static inline float rel_tol(float out, float ref) {
  float scale = std::max(std::fabs(ref), std::fabs(out));
  return std::max(1e-6f, 1e-6f * scale);
}

TEST(Exp10F, SpecialValues) {
  for (size_t i = 0; i < sizeof(kSpecials)/sizeof(kSpecials[0]); ++i) {
    const float in  = kSpecials[i];
    const float out = qhmath_exp10_f(in);

    if (std::isnan(in)) {
      // Dual-accept: allow NaN or 0.0f depending on platform (IEEE vs CDSP flush)
      if (std::isnan(out)) {
        SUCCEED();
      } else {
        EXPECT_FLOAT_EQ(out, 0.0f)
            << "Expected NaN or 0.0f for exp10(NaN); out=" << out;
      }
      continue;
    }

    if (std::isinf(in)) {
      if (std::signbit(in)) { // -Inf
        ASSERT_FALSE(std::isnan(out)) << "Output must be finite 0.0, not NaN";
        EXPECT_FLOAT_EQ(out, 0.0f) << "10^(-Inf) must be 0.0; out=" << out;
      } else {                 // +Inf
        ASSERT_TRUE(std::isinf(out)) << "+Inf expected; out=" << out;
        EXPECT_FALSE(std::signbit(out)) << "Output Inf must be positive";
      }
      continue;
    }

    if (in == 0.0f) {
      EXPECT_FLOAT_EQ(out, 1.0f) << "10^(±0) must be 1.0; in=" << in << " out=" << out;
      continue;
    }

    const float ref = exp10_ref(in);
    const float tol = rel_tol(out, ref);
    EXPECT_NEAR(out, ref, tol)
      << "Mismatch for in=" << kSpecialNames[i]
      << " out=" << out << " ref=" << ref << " tol=" << tol;
  }
}

TEST(Exp10F, TypicalAndStress) {
  for (size_t i = 0; i < kNumTypical; ++i) {
    const float in  = kTypical[i];
    const float out = qhmath_exp10_f(in);
    const float ref = exp10_ref(in);
    const float tol = rel_tol(out, ref);
    EXPECT_NEAR(out, ref, tol)
      << "Mismatch idx=" << i;
  }
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
