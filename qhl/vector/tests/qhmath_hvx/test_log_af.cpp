
/**
 *=============================================================================
 * @file
 *   test_log_af.cpp
 * @brief
 *   GoogleTest conversion for qhmath_hvx_log_af accuracy & invalid-input tests.
 *
 * @details
 *   - Ranges: { (0,5], (5,10], (10,100], (100,1000] } — regenerated if the draw
 *     is <= 0.0f to avoid log(0) or log of non-positive values.
 *   - Vector-length sweep 1..ARR_LEN, invalid-pointer cases, absolute tolerance 1.0f.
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

extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
}

#ifndef ARR_LEN
// Fallback only if headers don't provide ARR_LEN
static constexpr std::size_t ARR_LEN = 256;
#endif

namespace {
struct RangeF { float lo; float hi; };
static const RangeF kRanges[] = {
  { 0.0f,    5.0f },
  { 5.0f,   10.0f },
  { 10.0f, 100.0f },
  { 100.0f, 1000.0f }
};
static constexpr std::size_t kRangeCount = sizeof(kRanges) / sizeof(kRanges[0]);
static constexpr float kTolerance = 1.0f;
}

class LogAfTest : public ::testing::Test {
protected:
  std::vector<float> input;
  std::vector<float> output;
  std::vector<float> ref;
  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    input.resize(ARR_LEN);
    output.resize(ARR_LEN);
    ref.resize(ARR_LEN);
    GenerateInputs();
    GenerateReference();
  }
  
  void GenerateInputs() {
    std::uniform_int_distribution<std::size_t> pick(0, kRangeCount - 1);
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      const RangeF& r = kRanges[pick(rng)];
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      float v = 0.0f;
      // Regenerate until strictly positive
      while (v <= 0.0f) { v = dist(rng); }
      input[i] = v;
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      ref[i] = std::logf(input[i]);
    }
  }
};

TEST_F(LogAfTest, InvalidInputs) {
  struct Case { float* in; float* out; uint32_t len; int expect; };
  // Mirrors original invalid cases; last one (valid) is tested separately.
  Case cases[] = {
    { input.data(), output.data(), 0,        -1 },
    { input.data(), nullptr,       ARR_LEN,  -1 },
    { input.data(), nullptr,       0,        -1 },
    { nullptr,      output.data(), ARR_LEN,  -1 },
    { nullptr,      output.data(), 0,        -1 },
    { nullptr,      nullptr,       ARR_LEN,  -1 },
    { nullptr,      nullptr,       0,        -1 },
  };
  for (const auto& c : cases) {
    int ret = qhmath_hvx_log_af(c.in, c.out, c.len);
    EXPECT_EQ(ret, c.expect)
      << "Invalid case failed: in=" << static_cast<const void*>(c.in)
      << " out=" << static_cast<const void*>(c.out) << " len=" << c.len;
  }
}
/* validate the accuracy test*/
TEST_F(LogAfTest, AccuracyAcrossLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(output.begin(), output.end(), 0.0f);
    int ret = qhmath_hvx_log_af(input.data(), output.data(), len);
    ASSERT_EQ(ret, 0);
    for (uint32_t i = 0; i < len; ++i) {
      float err = std::fabs(ref[i] - output[i]);
      EXPECT_LE(err, kTolerance)
        << "idx=" << i << " len=" << len
        << " input=" << input[i]
        << " ref=" << ref[i]
        << " got=" << output[i]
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
