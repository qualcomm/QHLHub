#if RUN_ON_HVX == 1
int main() { return 0; }
#else

/**
 * GoogleTest wrapper for qhmath_hypot_f
 * Maintains exact API synchronization with qhmath.h:
 *   float qhmath_hypot_f(float a, float b);
 *
 * Patterned after the AcosAF reference: special-value coverage and accuracy vs. scalar reference.
 */
#include "gtest/gtest.h"
#include "qhmath.h"

#include <cmath>
#include <cstddef>
#include <limits>

static const float kA[] = {
  3.0f, -3.0f, 4.0f, 4.0f, -3.0f,
  INFINITY, -INFINITY, NAN, -NAN, 0.0f
};
static const float kB[] = {
  4.0f, 4.0f, 3.0f, -3.0f, -4.0f,
  0.0f, 0.0f, INFINITY, -INFINITY, NAN
};
static constexpr size_t kCount = sizeof(kA)/sizeof(kA[0]);

 static inline float hypot_ref(float a, float b) {
  // Infinity dominates: hypot(NaN, ±Inf) → +Inf
   if (std::isinf(a) || std::isinf(b)) return std::numeric_limits<float>::infinity();
   // If no infinity but any NaN → NaN
   if (std::isnan(a) || std::isnan(b)) return std::numeric_limits<float>::quiet_NaN();
   // Otherwise compute numerically
   return static_cast<float>(std::hypot(static_cast<double>(a), static_cast<double>(b)));
 }


TEST(HypotF, SpecialPairs) {
  for (size_t i = 0; i < kCount; ++i) {
    const float out = qhmath_hypot_f(kA[i], kB[i]);
    const float ref = hypot_ref(kA[i], kB[i]);
    if (std::isnan(ref)) {
      EXPECT_TRUE(std::isnan(out)) << "NaN propagation failed idx=" << i;
    } else if (std::isinf(ref)) {
      ASSERT_TRUE(std::isinf(out)) << "Infinity handling failed idx=" << i;
      EXPECT_EQ(std::signbit(out), std::signbit(ref)) << "Inf sign mismatch idx=" << i;
    } else {
      EXPECT_NEAR(out, ref, 1e-6f) << "Mismatch idx=" << i;
    }
  }
}

TEST(HypotF, Typical) {
  const float pairs[][2] = { {3.0f, 4.0f}, {-3.0f, -4.0f}, {5.0f, 12.0f}, {0.0f, 0.0f} };
  for (const auto& p : pairs) {
    const float out = qhmath_hypot_f(p[0], p[1]);
    const float ref = hypot_ref(p[0], p[1]);
    EXPECT_NEAR(out, ref, 1e-6f);
  }
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
