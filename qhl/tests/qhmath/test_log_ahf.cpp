#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_log_ahf.cpp
 * @brief
 *   GoogleTest conversion for qhmath_hvx_log_ahf accuracy & invalid-input tests.
 *
 * @details
 *   - Ranges: { (0,5], (5,10], (10,100], (100,1000], (1000,10000] } — regenerated
 *     if the draw is <= 0.0f to avoid log of non‑positive values.
 *   - Vector-length sweep 1..ARR_LEN, invalid-pointer cases, absolute tolerance 8.0f.
 *   - Compares as float (casting __fp16 at the call site) to avoid __fp16 by‑value ABI issues.
 *   - Optional SNR check via calculate_SNR_hf.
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
#include "qhdsp_test_common.h"
}

#ifndef ARR_LEN
static constexpr std::size_t ARR_LEN = 256;
#endif

namespace {
struct RangeF { float lo; float hi; };
static const RangeF kRanges[] = {
  { 0.0f,      5.0f },
  { 5.0f,     10.0f },
  { 10.0f,   100.0f },
  { 100.0f, 1000.0f },
  { 1000.0f, 10000.0f }
};
static constexpr std::size_t kRangeCount = sizeof(kRanges) / sizeof(kRanges[0]);
static constexpr float kTolerance = 8.0f;
}

class LogAhfTest : public ::testing::Test {
protected:
  std::vector<__fp16> input;
  std::vector<__fp16> output;
  std::vector<__fp16> ref;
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
      while (v <= 0.0f) { v = dist(rng); }
      input[i] = static_cast<__fp16>(v);
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      ref[i] = static_cast<__fp16>(std::logf(static_cast<float>(input[i])));
    }
  }
};

TEST_F(LogAhfTest, InvalidInputs) {
  struct Case { __fp16* in; __fp16* out; uint32_t len; int expect; };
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
    int ret = qhmath_hvx_log_ahf(c.in, c.out, c.len);
    EXPECT_EQ(ret, c.expect)
      << "Invalid case failed: in=" << static_cast<const void*>(c.in)
      << " out=" << static_cast<const void*>(c.out) << " len=" << c.len;
  }
}

TEST_F(LogAhfTest, AccuracyAcrossLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(output.begin(), output.end(), static_cast<__fp16>(0));
    int ret = qhmath_hvx_log_ahf(input.data(), output.data(), len);
    ASSERT_EQ(ret, 0);
    for (uint32_t i = 0; i < len; ++i) {
      const float got  = static_cast<float>(output[i]);
      const float refv = static_cast<float>(ref[i]);
      const float err  = std::fabs(refv - got);
      EXPECT_LE(err, kTolerance)
        << "idx=" << i << " len=" << len
        << " input=" << static_cast<float>(input[i])
        << " ref=" << refv
        << " got=" << got
        << " err=" << err;
    }
  }

  // Optional SNR (mirrors original)
  float snr = calculate_SNR_hf(output.data(), ref.data(), ARR_LEN);
  EXPECT_GT(snr, 0.0f);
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
