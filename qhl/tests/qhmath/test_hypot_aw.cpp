#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_hypot_aw.cpp
 * @brief
 *   GoogleTest conversion for qhmath_hvx_hypot_aw accuracy and invalid-input tests.
 *
 * @details
 *   This test mirrors the original C harness:
 *     - Input initialization across three int32_t ranges.
 *     - Invalid-input table covering nullptrs and zero sizes.
 *     - Positive/accuracy checks against a scalar reference:
 *         a_Q31 = a / 2^31, b_Q31 = b / 2^31, hypot_Q30 = hypot(a_Q31, b_Q31) * 2^30
 *     - Vector-length sweep 1..ARR_LEN to cover boundaries.
 *
 *   Conversion notes:
 *     - Uses project-provided macros/types via headers (e.g., ARR_LEN).
 *       Do NOT redefine those macros or typedefs locally.
 *     - Avoids reliance on header struct field names (e.g., test_invalid_w2):
 *       invalid cases are constructed with a local struct inside the tests.
 *     - Random ranges are expressed with signed int32_t boundaries (no narrowing).
 *
 *   Scaling/tolerance (aligned with the original intent):
 *     SCALE_Q31 = 2147483648.0f (2^31), SCALE_Q30 = 1073741824.0f (2^30), TOLERANCE = 26977042.
 *=============================================================================
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <random>
#include <algorithm>

extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
#include "qhmath.h"
}

class HypotAwTest : public ::testing::Test {
protected:
  // Use ARR_LEN from headers; do not redefine the macro.
  static constexpr float SCALE_Q31 = 2147483648.0f; // 2^31
  static constexpr float SCALE_Q30 = 1073741824.0f; // 2^30
  static constexpr int32_t TOLERANCE = 26977042;    // from original test

  // Test buffers
  // (Use raw arrays to mirror the C harness layout.)
  int32_t input_arr1[ARR_LEN];
  int32_t input_arr2[ARR_LEN];
  int32_t output[ARR_LEN];
  int32_t ref_output[ARR_LEN];

  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    FillRandomArray(input_arr1);
    FillRandomArray(input_arr2);
    std::fill(std::begin(output), std::end(output), 0);
    std::fill(std::begin(ref_output), std::end(ref_output), 0);
  }

  void FillRandomArray(int32_t* arr) {
    // Three signed ranges: [INT32_MIN, -1000], [-1000, 1000], [1000, INT32_MAX]
    static const std::pair<int32_t,int32_t> ranges[] = {
      { INT32_MIN, -1000 },
      { -1000,      1000 },
      {  1000,  INT32_MAX }
    };
    std::uniform_int_distribution<int> pick(0, 2);
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
      const auto& r = ranges[pick(rng)];
      std::uniform_int_distribution<int32_t> val_dist(r.first, r.second);
      arr[i] = val_dist(rng);
    }
  }

  void GenerateReference(uint32_t size) {
    for (uint32_t i = 0; i < size; ++i) {
      float a = static_cast<float>(input_arr1[i]) / SCALE_Q31;
      float b = static_cast<float>(input_arr2[i]) / SCALE_Q31;
      float h = std::sqrt(a * a + b * b);
      ref_output[i] = static_cast<int32_t>(h * SCALE_Q30);
    }
  }

  static int32_t AbsDiff(int32_t a, int32_t b) {
    int32_t d = a - b;
    return d < 0 ? -d : d;
  }
};

// -------------------------------------------------------------------------
// Out-of-class definitions for static constexpr members (C++11/14 friendly).
// These emit storage so the CDSP/Hexagon loader can relocate the symbols.
// -------------------------------------------------------------------------
constexpr float   HypotAwTest::SCALE_Q31;
constexpr float   HypotAwTest::SCALE_Q30;
constexpr int32_t HypotAwTest::TOLERANCE;

// -----------------------------------------------------------------------------
// Invalid-input tests
// -----------------------------------------------------------------------------
TEST_F(HypotAwTest, InvalidInputs) {
  // Build invalid cases with a local struct (avoid header field names).
  struct Case {
    int32_t* a;
    int32_t* b;
    int32_t* out;
    uint32_t size;
    int expect_res;   // -1 for invalid, 0 for valid
  };

  Case cases[] = {
    { input_arr1, input_arr2, output, 0,       -1 },
    { input_arr1, input_arr2, nullptr, ARR_LEN, -1 },
    { input_arr1, input_arr2, nullptr, 0,       -1 },
    { input_arr1, nullptr,    output, ARR_LEN,  -1 },
    { input_arr1, nullptr,    output, 0,        -1 },
    { input_arr1, nullptr,    nullptr, ARR_LEN, -1 },
    { input_arr1, nullptr,    nullptr, 0,       -1 },
    { nullptr,    input_arr2, output, ARR_LEN,  -1 },
    { nullptr,    input_arr2, output, 0,        -1 },
    { nullptr,    input_arr2, nullptr, ARR_LEN, -1 },
    { nullptr,    input_arr2, nullptr, 0,       -1 },
    { nullptr,    nullptr,    output, ARR_LEN,  -1 },
    { nullptr,    nullptr,    output, 0,        -1 },
    { nullptr,    nullptr,    nullptr, ARR_LEN, -1 },
    { nullptr,    nullptr,    nullptr, 0,       -1 },
    { input_arr1, input_arr2, output, ARR_LEN,   0 } // valid case
  };

  for (const auto& ti : cases) {
    if (ti.expect_res == -1) {
      int32_t ret = qhmath_hvx_hypot_aw(ti.a, ti.b, ti.out, ti.size);
      EXPECT_EQ(-1, ret) << "Failed for size=" << ti.size;
    }
  }
}

// -----------------------------------------------------------------------------
// Valid-input return value test
// -----------------------------------------------------------------------------
TEST_F(HypotAwTest, ValidInputReturn) {
  // last entry of the table is the valid case
  int32_t ret = qhmath_hvx_hypot_aw(input_arr1, input_arr2, output, ARR_LEN);
  EXPECT_EQ(0, ret);
}

// -----------------------------------------------------------------------------
// Accuracy / tolerance test – iterates over all vector lengths
// -----------------------------------------------------------------------------
TEST_F(HypotAwTest, AccuracyAgainstReference) {
  GenerateReference(ARR_LEN);
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(std::begin(output), std::end(output), 0);
    int32_t ret = qhmath_hvx_hypot_aw(input_arr1, input_arr2, output, len);
    EXPECT_EQ(0, ret) << "Function returned error for length " << len;

    for (uint32_t i = 0; i < len; ++i) {
      int32_t diff = AbsDiff(ref_output[i], output[i]);
      EXPECT_LE(diff, TOLERANCE)
        << "Mismatch at index " << i << " (len=" << len << "): "
        << "expected " << ref_output[i] << ", got " << output[i];
    }
  }
}

int main(int argc, char **argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#else

int main() { return 0; }

#endif // RUN_ON_HVX == 1
