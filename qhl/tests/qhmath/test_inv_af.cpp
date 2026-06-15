#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_inv_af.cpp
 * @brief
 *   GoogleTest conversion for qhmath_hvx_inv_af accuracy, boundary, and invalid-input tests.
 *
 * @details
 *   - Random input across three ranges; reference 1/x; vector-length sweep 1..ARR_LEN.
 *   - Zero-length guard and invalid-pointer checks.
 *   - Uses a local RangeF to avoid typedef conflicts; relies on ARR_LEN from headers.
 *=============================================================================
 */
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <random>
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
}

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

namespace {
struct RangeF { float lo; float hi; };
static const RangeF ranges0[] = {
  { -1000.0f, -100.0f },
  {  -100.0f,  100.0f },
  {   100.0f, 1000.0f }
};
constexpr float kTolerance = 0.05f;
}

class InvAfTest : public ::testing::Test {
protected:
  std::vector<float> input_arr;
  std::vector<float> output;
  std::vector<float> ref_output;
  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    input_arr.resize(ARR_LEN);
    output.resize(ARR_LEN);
    ref_output.resize(ARR_LEN);
    generateInput();
    generateReference();
  }

  void generateInput() {
    std::uniform_int_distribution<std::size_t> pick(0, sizeof(ranges0)/sizeof(ranges0[0]) - 1);
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      const RangeF& r = ranges0[pick(rng)];
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      float val = 0.0f;
      while (val == 0.0f) { val = dist(rng); } // avoid division by zero
      input_arr[i] = val;
    }
  }

  void generateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      ref_output[i] = 1.0f / input_arr[i];
    }
  }

  static bool closeEnough(float a, float b, float tol = kTolerance) {
    return std::fabs(a - b) <= tol;
  }
};

TEST_F(InvAfTest, ComputesInverseForVariousLengths) {
  for (std::uint32_t len = 1; len <= static_cast<std::uint32_t>(ARR_LEN); ++len) {
    std::fill(output.begin(), output.end(), 0.0f);
    qhmath_hvx_inv_af(input_arr.data(), output.data(), len);
    for (std::uint32_t i = 0; i < len; ++i) {
      EXPECT_TRUE(InvAfTest::closeEnough(output[i], ref_output[i]))
        << "Mismatch at length " << len << ", index " << i
        << ": input=" << input_arr[i]
        << ", got=" << output[i]
        << ", expected=" << ref_output[i];
    }
  }
}

TEST_F(InvAfTest, HandlesZeroLengthGracefully) {
  std::fill(output.begin(), output.end(), 12345.0f);
  qhmath_hvx_inv_af(input_arr.data(), output.data(), 0);
  for (float v : output) {
    EXPECT_FLOAT_EQ(v, 12345.0f) << "Output modified for zero length";
  }
}

TEST(InvAfInvalidInput, NullInputPointer) {
  std::vector<float> out(ARR_LEN, 0.0f);
#if defined(GTEST_HAS_DEATH_TEST) && GTEST_HAS_DEATH_TEST
  EXPECT_DEATH({ qhmath_hvx_inv_af(nullptr, out.data(), ARR_LEN); }, ".*");
#else
  qhmath_hvx_inv_af(nullptr, out.data(), ARR_LEN);
  SUCCEED();
#endif
}

TEST(InvAfInvalidInput, NullOutputPointer) {
  std::vector<float> in(ARR_LEN, 1.0f);
#if defined(GTEST_HAS_DEATH_TEST) && GTEST_HAS_DEATH_TEST
  EXPECT_DEATH({ qhmath_hvx_inv_af(in.data(), nullptr, ARR_LEN); }, ".*");
#else
  qhmath_hvx_inv_af(in.data(), nullptr, ARR_LEN);
  SUCCEED();
#endif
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
