#if RUN_ON_HVX == 1


/**
 * GoogleTest Migration Notes for test_exp2_ahf.c:
 * ------------------------------------------------
 * Original logic tested qhmath_hvx_exp2_ahf with:
 * - Invalid inputs (NULL pointers, zero size)
 * - Positive case (valid arrays, full length)
 * - Typical flow (random ranges, varying vector lengths)
 * - Boundary checks (length = 0, length = ARR_LEN)
 *
 * Original macros/logic and replacements:
 * - INIT_INPUT_FLOAT16 -> FillInputRandom() helper (std::mt19937)
 * - TEST_INVALID_INPUT_A1 -> Explicit loop over test_invalid structs with EXPECT_EQ
 * - generate_ref_output -> GenerateReference() helper using std::exp2
 * - Tolerance check -> EXPECT_NEAR with tolerance = 8.0f
 * - Loops over sizes -> Parameterized test (LengthTest) iterating 1..ARR_LEN
 */
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <algorithm>

// C interfaces
extern "C" {
#include "qhmath_hvx.h"
}

#ifndef ARR_LEN
constexpr std::size_t ARR_LEN = 256;
#endif

struct TestInvalid {
  __fp16* input_arr;
  __fp16* output;
  uint32_t length;
  int32_t expect_res;
};

class Exp2AHFTest : public ::testing::Test {
protected:
  __fp16 input_arr[ARR_LEN];
  __fp16 output[ARR_LEN];
  __fp16 ref_output[ARR_LEN];
  std::mt19937 rng{std::random_device{}()};

  struct Range { float lo; float hi; };
  const std::vector<Range> ranges0 = {
    {-10.0f, -5.0f},
    { -5.0f,  0.0f},
    {  0.0f,  5.0f}
  };

  const float tolerance = 8.0f;

  void FillInputRandom() {
    std::uniform_int_distribution<std::size_t> range_dist(0, ranges0.size() - 1);
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      const Range& r = ranges0[range_dist(rng)];
      std::uniform_real_distribution<float> val_dist(r.lo, r.hi);
      input_arr[i] = static_cast<__fp16>(val_dist(rng));
    }
  }

  void GenerateReference(std::size_t size) {
    for (std::size_t i = 0; i < size; ++i) {
      ref_output[i] = static_cast<__fp16>(std::exp2f(static_cast<float>(input_arr[i])));
    }
  }

  // ✅ Avoid __fp16 by-value in the ABI; compare as float
  static void ExpectNearFp16AsFloat(float actual, float expected, float tol) {
    float diff = std::fabs(actual - expected);
    EXPECT_LE(diff, tol) << "actual=" << actual << " expected=" << expected;
  }
};

TEST_F(Exp2AHFTest, InvalidInputs) {
  std::vector<TestInvalid> test_data = {
    {input_arr, output, 0, -1},
    {input_arr, nullptr, ARR_LEN, -1},
    {input_arr, nullptr, 0, -1},
    {nullptr, output, ARR_LEN, -1},
    {nullptr, output, 0, -1},
    {nullptr, nullptr, ARR_LEN,-1},
    {nullptr, nullptr, 0, -1},
    {input_arr, output, ARR_LEN, 0}
  };

  FillInputRandom();

  for (const auto& tc : test_data) {
    int32_t ret = qhmath_hvx_exp2_ahf(tc.input_arr, tc.output, tc.length);
    EXPECT_EQ(ret, tc.expect_res) << "length=" << tc.length
                                  << " input=" << static_cast<const void*>(tc.input_arr)
                                  << " output=" << static_cast<const void*>(tc.output);
  }
}

class LengthTest : public Exp2AHFTest,
                   public ::testing::WithParamInterface<std::size_t> {};

TEST_P(LengthTest, CompareAgainstReference) {
  const std::size_t len = GetParam();

  FillInputRandom();
  GenerateReference(ARR_LEN);

  std::memset(output, 0, sizeof(output));

  int32_t ret = qhmath_hvx_exp2_ahf(input_arr, output, static_cast<uint32_t>(len));
  EXPECT_EQ(ret, 0) << "Function should succeed for valid length";

  for (std::size_t i = 0; i < len; ++i) {
    // Cast to float when comparing to avoid __fp16 by-value parameters
    ExpectNearFp16AsFloat(static_cast<float>(output[i]),
                          static_cast<float>(ref_output[i]),
                          tolerance);
  }
}

INSTANTIATE_TEST_SUITE_P(
  VaryingLengths,
  LengthTest,
  ::testing::Range<std::size_t>(1, ARR_LEN + 1)
);

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#else
// Non-HVX builds/hosts: compile a trivial main that skips tests.
int main() { return 0; }
#endif

#else

int main() { return 0; }

#endif // RUN_ON_HVX == 1
