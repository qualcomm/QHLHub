#if RUN_ON_HVX == 1


/**
 * GTest conversion of test_hypot_af.c
 * Mirrors ranges, reference, and length loop with tolerance.
 */
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
#include <random>
#include <algorithm>

extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
}

// Fallback if ARR_LEN isn't defined
#ifndef ARR_LEN
static constexpr std::size_t ARR_LEN = 256;
#endif

// Use project's range_float_t (do NOT redefine)
static range_float_t ranges0[] = {
  { -10.0f, -1.0f },
  {  -1.0f,  1.0f },
  {   1.0f, 10.0f }
};

static constexpr float kTolerance = 0.001f;

class HypotAfTest : public ::testing::Test {
protected:
  std::vector<float> input_a, input_b, ref_output, output;
  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    input_a.resize(ARR_LEN);
    input_b.resize(ARR_LEN);
    ref_output.resize(ARR_LEN);
    output.resize(ARR_LEN);
    FillRandom(input_a);
    FillRandom(input_b);
    GenerateReference();
  }

  void FillRandom(std::vector<float>& vec) {
    std::uniform_int_distribution<std::size_t> pick(0, 2);
    for (std::size_t i = 0; i < vec.size(); ++i) {
      const auto& r = ranges0[pick(rng)];
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      vec[i] = dist(rng);
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      float a2 = input_a[i] * input_a[i];
      float b2 = input_b[i] * input_b[i];
      ref_output[i] = std::sqrtf(a2 + b2);
    }
  }
};

TEST_F(HypotAfTest, ZeroSizeDoesNothing) {
  std::fill(output.begin(), output.end(), 0.0f);
  qhmath_hvx_hypot_af(input_a.data(), input_b.data(), output.data(), 0);
  for (float v : output) {
    EXPECT_FLOAT_EQ(v, 0.0f);
  }
}

TEST_F(HypotAfTest, MatchesReferenceForVariousLengths) {
  for (std::size_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(output.begin(), output.end(), 0.0f);
    int ret = qhmath_hvx_hypot_af(input_a.data(), input_b.data(), output.data(),
                                  static_cast<uint32_t>(len));
    ASSERT_EQ(ret, 0) << "Return code mismatch for len=" << len;
    for (std::size_t i = 0; i < len; ++i) {
      EXPECT_NEAR(output[i], ref_output[i], kTolerance)
        << "Mismatch at i=" << i << " len=" << len;
    }
  }
}

TEST_F(HypotAfTest, SingleElement) {
  std::fill(output.begin(), output.end(), 0.0f);
  int ret = qhmath_hvx_hypot_af(input_a.data(), input_b.data(), output.data(), 1);
  ASSERT_EQ(ret, 0);
  EXPECT_NEAR(output[0], ref_output[0], kTolerance);
}

TEST_F(HypotAfTest, FullLength) {
  std::fill(output.begin(), output.end(), 0.0f);
  int ret = qhmath_hvx_hypot_af(input_a.data(), input_b.data(), output.data(),
                                static_cast<uint32_t>(ARR_LEN));
  ASSERT_EQ(ret, 0);
  for (std::size_t i = 0; i < ARR_LEN; ++i) {
    EXPECT_NEAR(output[i], ref_output[i], kTolerance)
      << "Mismatch at i=" << i << " full length";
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
