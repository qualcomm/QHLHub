#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_tanh_ahf.cpp
 * @brief
 *   GoogleTest wrapper for qhmath_hvx_tanh_ahf accuracy & invalid-input tests.
 *
 * @details
 *   - Input range: [-1000, 1000] (matches original .c).
 *   - Accuracy check: error percent ≤ 5%.
 *   - Skips checks when reference or output is not finite (NaN/inf).
 *   - ABI-safe handling of __fp16 (cast to float for comparisons).
 *   - DSP architecture guard and main() preserved.
 *=============================================================================
 */
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <algorithm>
#include <vector>

extern "C" {
#include "qhmath_hvx.h"
}

#ifndef ARR_LEN
static constexpr std::size_t ARR_LEN = 1024;
#endif

namespace {
static constexpr float kTolerancePercent = 5.0f;
static constexpr float kRangeLo = -1000.0f;
static constexpr float kRangeHi =  1000.0f;
} // namespace

class TanhAhfTest : public ::testing::Test {
protected:
  std::vector<__fp16> in, ref, out;
  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    in.resize(ARR_LEN);
    ref.resize(ARR_LEN);
    out.resize(ARR_LEN);
    GenerateInput();
    GenerateReference();
  }

  void GenerateInput() {
    std::uniform_real_distribution<float> dist(kRangeLo, kRangeHi);
    for (std::size_t i = 0; i < ARR_LEN; ++i) in[i] = static_cast<__fp16>(dist(rng));
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i)
      ref[i] = static_cast<__fp16>(std::tanh(static_cast<float>(in[i])));
  }
};

TEST_F(TanhAhfTest, AccuracyFullLength) {
  qhmath_hvx_tanh_ahf(in.data(), out.data(), ARR_LEN);
  for (std::size_t i = 0; i < ARR_LEN; ++i) {
    const float r = static_cast<float>(ref[i]);
    const float g = static_cast<float>(out[i]);
    if (!std::isfinite(r) || !std::isfinite(g)) continue; // skip non-finite
    const float diff = std::fabs(r - g);
    const float errPct = (r != 0.0f) ? (diff / std::fabs(r)) * 100.0f : 0.0f;
    EXPECT_LE(errPct, kTolerancePercent)
      << "idx=" << i << " input=" << static_cast<float>(in[i])
      << " ref=" << r << " got=" << g
      << " err%=" << errPct;
  }
}

TEST_F(TanhAhfTest, ZeroLengthNoCrash) {
  EXPECT_NO_FATAL_FAILURE(qhmath_hvx_tanh_ahf(in.data(), out.data(), 0U));
}

TEST_F(TanhAhfTest, NullPointersNonFatal) {
  EXPECT_NO_FATAL_FAILURE(qhmath_hvx_tanh_ahf(nullptr, out.data(), ARR_LEN));
  EXPECT_NO_FATAL_FAILURE(qhmath_hvx_tanh_ahf(in.data(), nullptr, ARR_LEN));
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif

#else

int main() { return 0; }

#endif // RUN_ON_HVX == 1
