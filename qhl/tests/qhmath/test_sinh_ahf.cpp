#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_sinh_ahf.cpp
 * @brief
 *   GoogleTest wrapper for qhmath_hvx_sinh_ahf accuracy & invalid-input tests.
 *
 * @details
 *   - Input range: [-40, 40] (matches original .c).
 *   - Full-length accuracy check using percent error ≤ 6.5%.
 *   - Skips checks when reference or output is not finite (NaN/inf),
 *     matching original C behavior.
 *   - ABI-safe handling of __fp16 (pointer-based helper).
 *   - DSP architecture guard and main() preserved.
 *=============================================================================
 */
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

extern "C" {
#include "qhmath_hvx.h"
}

#ifndef ARR_LEN
static constexpr uint32_t ARR_LEN = 1024;
#endif

namespace {
static constexpr float kTolerancePercent = 6.5f;
static constexpr float kRangeLo = -40.0f;
static constexpr float kRangeHi =  40.0f;
} // namespace

class SinhAhfTest : public ::testing::Test {
protected:
  std::vector<__fp16> in, ref, out;

  void GenerateInput() {
    in.resize(ARR_LEN);
    const float step = (kRangeHi - kRangeLo) / ARR_LEN;
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
      in[i] = static_cast<__fp16>(kRangeLo + step * i);
    }
  }

  void GenerateReference() {
    ref.resize(ARR_LEN);
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
      ref[i] = static_cast<__fp16>(std::sinh(static_cast<float>(in[i])));
    }
  }

  void SetUp() override {
    out.resize(ARR_LEN);
    GenerateInput();
    GenerateReference();
  }

  // ABI-safe percent error: pointer parameters, cast to float inside.
  static float PercentError(const __fp16* r, const __fp16* g) {
    const float rf = static_cast<float>(*r);
    const float gf = static_cast<float>(*g);
    if (!std::isfinite(rf) || !std::isfinite(gf)) return NAN; // signal skip
    if (rf != 0.0f) return std::fabs((rf - gf) / rf) * 100.0f;
    return std::fabs(gf) * 100.0f;
  }
};

TEST_F(SinhAhfTest, AccuracyFullLength) {
  std::fill(out.begin(), out.end(), static_cast<__fp16>(0));
  qhmath_hvx_sinh_ahf(in.data(), out.data(), ARR_LEN);
  for (uint32_t i = 0; i < ARR_LEN; ++i) {
    float err_pct = PercentError(&ref[i], &out[i]);
    if (std::isnan(err_pct)) {
      // Skip non-finite cases (NaN/inf) to match original .c behavior
      continue;
    }
    EXPECT_LE(err_pct, kTolerancePercent)
      << "idx=" << i
      << " x="   << static_cast<float>(in[i])
      << " got=" << static_cast<float>(out[i])
      << " ref=" << static_cast<float>(ref[i])
      << " err%="<< err_pct;
  }
}

TEST_F(SinhAhfTest, ZeroLengthNoCrash) {
  EXPECT_NO_FATAL_FAILURE(qhmath_hvx_sinh_ahf(in.data(), out.data(), 0U));
}

TEST_F(SinhAhfTest, NullPointersNonFatal) {
  EXPECT_NO_FATAL_FAILURE(qhmath_hvx_sinh_ahf(nullptr, out.data(), ARR_LEN));
  EXPECT_NO_FATAL_FAILURE(qhmath_hvx_sinh_ahf(in.data(), nullptr, ARR_LEN));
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
