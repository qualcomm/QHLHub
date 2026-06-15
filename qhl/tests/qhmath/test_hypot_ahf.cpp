#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_hypot_ah.cpp
 * @brief
 *   GoogleTest conversion for qhmath_hvx_hypot_ah accuracy and invalid-input tests.
 *
 * @details
 *   This file mirrors the original C test behavior:
 *     - Input initialisation over three signed int16_t ranges.
 *     - Invalid-input coverage for nullptrs and zero lengths.
 *     - Positive/accuracy checks against a scalar reference computed as:
 *         a_q15 = a / 2^15, b_q15 = b / 2^15, hypot_q14 = hypot(a_q15, b_q15) * 2^14
 *     - Vector-length sweep from 1..ARR_LEN to exercise boundaries.
 *
 *   Conversion notes:
 *     - Uses project-provided macros/constants via headers (e.g., ARR_LEN).
 *       Do NOT redefine those macros locally.
 *     - Avoids redefining project structs (e.g., test_invalid_h2). Instead,
 *       invalid cases are constructed with a local struct inside the test body.
 *     - Random ranges are expressed in signed int16_t with proper casting
 *       (no narrowing warnings).
 *
 *   Scaling/tolerance (consistent with the original intent):
 *     SCALE_Q15 = 32768.0f (2^15), SCALE_Q14 = 16384.0f (2^14), TOLERANCE = 408.
 *
 *=============================================================================
 */
#if __HEXAGON_ARCH__ >= 68
#include <gtest/gtest.h>
#include <cstdint>
#include <vector>
#include <cstring>
#include <random>
#include <cmath>

// Original project headers (C linkage)
extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
#include "qhmath.h"
}

class HypotAHTest : public ::testing::Test {
protected:
  // Use ARR_LEN from headers; do not redefine the macro.
  static constexpr float SCALE_Q15 = 32768.0f; // 2^15
  static constexpr float SCALE_Q14 = 16384.0f; // 2^14
  static constexpr int16_t TOLERANCE = 408;    // allowed absolute error (domain-specific)

  std::vector<int16_t> input_arr1;
  std::vector<int16_t> input_arr2;
  std::vector<int16_t> output;
  std::vector<int16_t> ref_output;

  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    input_arr1.resize(ARR_LEN);
    input_arr2.resize(ARR_LEN);
    output.resize(ARR_LEN);
    ref_output.resize(ARR_LEN);
    FillInputArray(input_arr1);
    FillInputArray(input_arr2);
    generateRefOutput(ARR_LEN);
  }

  void FillInputArray(std::vector<int16_t>& arr) {
    // Three signed ranges: [INT16_MIN, -100], [-100, 100], [100, INT16_MAX]
    static const std::pair<int16_t,int16_t> ranges[] = {
      { INT16_MIN, static_cast<int16_t>(-100) },
      { static_cast<int16_t>(-100), static_cast<int16_t>(100) },
      { static_cast<int16_t>(100), INT16_MAX }
    };
    std::uniform_int_distribution<int> pick(0, 2);
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
      const auto& r = ranges[pick(rng)];
      std::uniform_int_distribution<int16_t> val_dist(r.first, r.second);
      arr[i] = val_dist(rng);
    }
  }

  void generateRefOutput(uint32_t size) {
    for (uint32_t i = 0; i < size; ++i) {
      float a = static_cast<float>(input_arr1[i]) / SCALE_Q15;
      float b = static_cast<float>(input_arr2[i]) / SCALE_Q15;
      float hypotv = std::sqrt(a * a + b * b);
      ref_output[i] = static_cast<int16_t>(hypotv * SCALE_Q14);
    }
  }

  void RunAndValidate(uint32_t len) {
    std::fill(output.begin(), output.end(), 0);
    int ret = qhmath_hvx_hypot_ah(input_arr1.data(),
                                  input_arr2.data(),
                                  output.data(),
                                  len);
    EXPECT_EQ(ret, 0) << "Kernel returned unexpected value for length " << len;
    for (uint32_t i = 0; i < len; ++i) {
      const int32_t diff = static_cast<int32_t>(ref_output[i]) - static_cast<int32_t>(output[i]);
      const int32_t abs_diff = diff < 0 ? -diff : diff;
      EXPECT_LE(abs_diff, static_cast<int32_t>(TOLERANCE))
        << "Mismatch at index " << i << " (len=" << len << "): "
        << "input1=" << input_arr1[i] << " input2=" << input_arr2[i]
        << " expected=" << ref_output[i] << " got=" << output[i];
    }
  }
};

// ----------------------
// Invalid-input tests
// ----------------------
TEST_F(HypotAHTest, InvalidInputs) {
  // Local case struct to avoid reliance on header field names.
  struct Case {
    const int16_t* a;
    const int16_t* b;
    int16_t* out;
    uint32_t size;
    int expected_ret;
  };

  std::vector<Case> cases = {
    { nullptr,                nullptr,               nullptr,               ARR_LEN, -1 },
    { nullptr,                nullptr,               nullptr,               0,       -1 },
    { nullptr,                input_arr2.data(),     nullptr,               ARR_LEN, -1 },
    { nullptr,                input_arr2.data(),     nullptr,               0,       -1 },
    { nullptr,                input_arr2.data(),     output.data(),         ARR_LEN, -1 },
    { nullptr,                input_arr2.data(),     output.data(),         0,       -1 },
    { input_arr1.data(),      nullptr,               nullptr,               ARR_LEN, -1 },
    { input_arr1.data(),      nullptr,               nullptr,               0,       -1 },
    { input_arr1.data(),      nullptr,               output.data(),         ARR_LEN, -1 },
    { input_arr1.data(),      nullptr,               output.data(),         0,       -1 },
    { input_arr1.data(),      input_arr2.data(),     nullptr,               ARR_LEN, -1 },
    { input_arr1.data(),      input_arr2.data(),     nullptr,               0,       -1 },
    { input_arr1.data(),      input_arr2.data(),     output.data(),         0,       -1 },
    { input_arr1.data(),      input_arr2.data(),     output.data(),         ARR_LEN,  0 } // valid case
  };

  for (const auto& tc : cases) {
    int ret = qhmath_hvx_hypot_ah(const_cast<int16_t*>(tc.a),
                                  const_cast<int16_t*>(tc.b),
                                  tc.out,
                                  tc.size);
    EXPECT_EQ(ret, tc.expected_ret)
      << "Failed for case (a=" << static_cast<const void*>(tc.a)
      << ", b=" << static_cast<const void*>(tc.b)
      << ", out=" << static_cast<const void*>(tc.out)
      << ", size=" << tc.size << ")";
  }
}

// ----------------------
// Accuracy across lengths
// ----------------------
TEST_F(HypotAHTest, AccuracyAcrossLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    RunAndValidate(len);
  }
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
