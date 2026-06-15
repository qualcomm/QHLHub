#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_tan_ahf.cpp
 * @brief
 *   GoogleTest wrapper for qhmath_hvx_tan_ahf accuracy tests.
 *
 * @details
 *   - Input ranges: { [-50,-1.5], [-1.5,1.5], [1.5,50] } (from original .c).
 *   - Vector-length sweep 1..ARR_LEN.
 *   - Hybrid accuracy check:
 *       * Absolute tolerance: 0.2f (original .c)
 *       * Relative tolerance: 5e-3 (0.5%) for large magnitudes
 *   - Skips checks when ref or got is not finite (NaN/±inf), matching original
 *     behavior where NaN never triggered failure.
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
#include "qhblas_test.h"
}

#ifndef ARR_LEN
static constexpr std::size_t ARR_LEN = 256;
#endif

namespace {
struct RangeF { float lo; float hi; };

// Original ranges (from test_tan_ahf.c)
static const RangeF kRanges[] = {
  { -50.0f, -1.5f },
  {  -1.5f,  1.5f },
  {   1.5f, 50.0f },
};
static constexpr std::size_t kRangeCount = sizeof(kRanges) / sizeof(kRanges[0]);

// Tolerances: keep original absolute; add modest relative tolerance for large outputs.
static constexpr float kAbsTol = 0.2f;
static constexpr float kRelTol = 5e-3f;  // 0.5%
} // namespace

class TanAhfTest : public ::testing::Test {
protected:
  std::vector<__fp16> in, ref, out;
  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    in.resize(ARR_LEN);
    ref.resize(ARR_LEN);
    out.resize(ARR_LEN);
    GenerateInputs();
    GenerateReference();
  }

  void GenerateInputs() {
    std::uniform_int_distribution<std::size_t> pick(0, kRangeCount - 1);
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      const RangeF& r = kRanges[pick(rng)];
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      in[i] = static_cast<__fp16>(dist(rng));
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      ref[i] = static_cast<__fp16>(std::tanf(static_cast<float>(in[i])));
    }
  }
};

TEST_F(TanAhfTest, AccuracyAcrossLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(out.begin(), out.end(), static_cast<__fp16>(0));
    int ret = qhmath_hvx_tan_ahf(in.data(), out.data(), len);
    ASSERT_EQ(ret, 0);

    for (uint32_t i = 0; i < len; ++i) {
      const float r = static_cast<float>(ref[i]);
      const float g = static_cast<float>(out[i]);

      // Skip non-finite values (NaN/±inf) to mirror original .c behavior.
      if (!std::isfinite(r) || !std::isfinite(g)) {
        SCOPED_TRACE(::testing::Message()
          << "idx=" << i << " len=" << len
          << " input=" << static_cast<float>(in[i])
          << " ref=" << r << " got=" << g << " (skipped non-finite)");
        continue;
      }

      const float absErr = std::fabs(r - g);
      const float scale  = std::max(std::fabs(r), 1.0f);
      const float relErr = absErr / scale;

      const bool ok = (absErr <= kAbsTol) || (relErr <= kRelTol);
      EXPECT_TRUE(ok)
        << "idx=" << i << " len=" << len
        << " input=" << static_cast<float>(in[i])
        << " ref=" << r << " got=" << g
        << " absErr=" << absErr << " relErr=" << relErr
        << " (absTol=" << kAbsTol << ", relTol=" << kRelTol << ")";
    }
  }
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
