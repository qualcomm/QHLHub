#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_rsqrt_ahf.cpp
 * @brief
 *   GoogleTest wrapper for qhmath_hvx_rsqrt_ahf accuracy & invalid-input tests.
 *
 * @details
 *   - Ranges: { (0,10], (10,100] } (matches original .c).             // turn10search2
 *   - Invalid-input matrix mirrored; expected returns {-1, 0}.         // turn10search2
 *   - Vector-length sweep 1..ARR_LEN; absolute tolerance=0.2f.
 *   - Uses pointer-based operations on __fp16 (no __fp16 by-value funcs).
 *   - Architecture guard and main() preserved.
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

static const RangeF kRanges[] = {
  { 0.0f, 10.0f },
  { 10.0f, 100.0f },
};
static constexpr std::size_t kRangeCount = sizeof(kRanges) / sizeof(kRanges[0]);

static constexpr float kTolerance = 0.2f; // original tolerance
} // namespace

class RsqrtAhfTest : public ::testing::Test {
protected:
  std::vector<__fp16> in, out, ref;
  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    in.resize(ARR_LEN);
    out.resize(ARR_LEN);
    ref.resize(ARR_LEN);
    GenerateInputs();
    GenerateReference();
  }

  void GenerateInputs() {
    std::uniform_int_distribution<std::size_t> pick(0, kRangeCount - 1);
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      const RangeF& r = kRanges[pick(rng)];
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      const float v = dist(rng);
      in[i] = static_cast<__fp16>(v);
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      const float v = static_cast<float>(in[i]);
      ref[i] = static_cast<__fp16>(1.0f / std::sqrt(v));
    }
  }
};

TEST_F(RsqrtAhfTest, InvalidInputs) {
  struct Case { __fp16* in; __fp16* out; uint32_t len; int expect; };
  Case cases[] = {
    { in.data(), out.data(), 0,      -1 },
    { in.data(), nullptr,    ARR_LEN, -1 },
    { in.data(), nullptr,    0,      -1 },
    { nullptr,   out.data(), ARR_LEN, -1 },
    { nullptr,   out.data(), 0,      -1 },
    { nullptr,   nullptr,    ARR_LEN, -1 },
    { nullptr,   nullptr,    0,      -1 },
    { in.data(), out.data(), ARR_LEN,  0 }, // valid
  };

  for (const auto& c : cases) {
    if (c.out) std::memset(c.out, 0, sizeof(__fp16) * ARR_LEN);
    int ret = qhmath_hvx_rsqrt_ahf(c.in, c.out, c.len);
    EXPECT_EQ(ret, c.expect)
      << "Invalid case failed: in=" << static_cast<const void*>(c.in)
      << " out=" << static_cast<const void*>(c.out)
      << " len=" << c.len;
  }
}

TEST_F(RsqrtAhfTest, AccuracyAcrossLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(out.begin(), out.end(), static_cast<__fp16>(0));
    int ret = qhmath_hvx_rsqrt_ahf(in.data(), out.data(), len);
    ASSERT_EQ(ret, 0);

    for (uint32_t i = 0; i < len; ++i) {
      const float r = static_cast<float>(ref[i]);
      const float g = static_cast<float>(out[i]);
      const float err = std::fabs(r - g);
      EXPECT_LE(err, kTolerance)
        << "idx=" << i << " len=" << len
        << " x=" << static_cast<float>(in[i])
        << " ref=" << r << " got=" << g
        << " err=" << err;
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
