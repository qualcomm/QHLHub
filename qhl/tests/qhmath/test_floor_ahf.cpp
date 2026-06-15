#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *  test_floor_ahf.cpp
 * @brief
 *  GoogleTest conversion for qhmath_hvx_floor_ahf accuracy and invalid-input tests.
 *
 *  Notes:
 *  - Mirrors ranges, invalid cases, and reference calculation from the original C test.
 *  - Uses __fp16 arrays for inputs/outputs (no __fp16 by-value parameters).
 *  - Compares results as float to satisfy host ABI/toolchain constraints.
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

// Fallback if ARR_LEN isn't defined in project headers
#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

// Use project's range_float_t (provided by common headers in your tree).
// Do NOT redefine it here; the original C test uses {lo, hi} fields. 
static range_float_t ranges0[] = {
  { -100.0f, -10.0f },
  {  -10.0f,  -0.001f },
  {   -0.001f,  0.001f },
  {    0.001f, 10.0f },
  {   10.0f, 100.0f }
};

struct TestInvalid {
  __fp16*   input_arr;
  __fp16*   output;
  uint32_t  length;
  int32_t   expect_res;
};

class FloorAHFTest : public ::testing::Test {
protected:
  // Test buffers
  __fp16 input_arr[ARR_LEN];
  __fp16 output[ARR_LEN];
  __fp16 ref_output[ARR_LEN];

  void SetUp() override {
    FillInputRandom(input_arr, ARR_LEN);
    GenerateReference(input_arr, ref_output, ARR_LEN);
    std::memset(output, 0, sizeof(output));
  }

  // Generate random inputs within the defined ranges (instance-safe helper)
  static void FillInputRandom(__fp16* dst, std::size_t size) {
    std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<std::size_t> pick(0, sizeof(ranges0)/sizeof(ranges0[0]) - 1);
    for (std::size_t i = 0; i < size; ++i) {
      const auto& r = ranges0[pick(rng)];
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      dst[i] = static_cast<__fp16>(dist(rng));
    }
  }

  // Compute reference using floorf(float(value)) → cast back to __fp16
  static void GenerateReference(const __fp16* in, __fp16* ref, uint32_t size) {
    for (uint32_t i = 0; i < size; ++i) {
      ref[i] = static_cast<__fp16>(std::floorf(static_cast<float>(in[i])));
    }
  }

  // Compare __fp16 arrays as float, with a small tolerance suitable for half precision
  static void ExpectArraysNear(const __fp16* actual, const __fp16* expected,
                               uint32_t size, float tol = 1e-3f) {
    for (uint32_t i = 0; i < size; ++i) {
      float a = static_cast<float>(actual[i]);
      float e = static_cast<float>(expected[i]);
      EXPECT_NEAR(a, e, tol) << "Mismatch at index " << i;
    }
  }
};

// ----------------------
// Invalid-input test
// ----------------------
TEST_F(FloorAHFTest, InvalidInputs) {
  // Build the invalid-cases table at runtime using this fixture's buffers.
  const TestInvalid cases[] = {
    { this->input_arr, this->output, 0, -1 },
    { this->input_arr, nullptr, ARR_LEN, -1 },
    { this->input_arr, nullptr, 0, -1 },
    { nullptr, this->output, ARR_LEN, -1 },
    { nullptr, this->output, 0, -1 },
    { nullptr, nullptr, ARR_LEN, -1 },
    { nullptr, nullptr, 0, -1 }
  };

  for (const auto& c : cases) {
    int32_t ret = qhmath_hvx_floor_ahf(c.input_arr, c.output, c.length);
    EXPECT_EQ(ret, c.expect_res)
      << "Failed: input=" << static_cast<const void*>(c.input_arr)
      << " output=" << static_cast<const void*>(c.output)
      << " length=" << c.length;
  }
}

// ----------------------
// Positive/accuracy test
// ----------------------
TEST_F(FloorAHFTest, ValidInputFullLength) {
  int32_t ret = qhmath_hvx_floor_ahf(this->input_arr, this->output, ARR_LEN);
  ASSERT_EQ(ret, 0);
  ExpectArraysNear(this->output, this->ref_output, ARR_LEN);
}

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
