#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_inv_ahf.cpp
 * @brief
 *   GoogleTest conversion for qhmath_hvx_inv_ahf accuracy tests.
 *
 * @details
 *   - Mirrors the original C test behavior: random input across ranges,
 *     reference 1/x, and vector-length sweep 1..ARR_LEN.
 *   - Uses project-provided headers (ARR_LEN, calculate_SNR_hf).
 *   - __fp16 arrays are used for inputs/outputs; comparisons are done as float
 *     (to avoid host ABI restrictions on passing __fp16 by value).
 *=============================================================================
 */
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <random>
#include <cmath>

extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
#include "qhdsp_test_common.h"
}

#ifndef ARR_LEN
// Fallback only if headers don't provide ARR_LEN
constexpr std::size_t ARR_LEN = 256;
#endif

// Generate random input across three ranges (float -> half).
static void GenerateInput(__fp16* arr, std::size_t len) {
  struct RangeF { float lo; float hi; };
  static const RangeF ranges0[] = {
    { -1000.0f, -100.0f },
    {  -100.0f,  100.0f },
    {   100.0f, 1000.0f }
  };
  constexpr std::size_t kRangeCnt = sizeof(ranges0) / sizeof(ranges0[0]);
  std::mt19937 rng(0xDEADBEEF); // deterministic
  std::uniform_int_distribution<std::size_t> pick(0, kRangeCnt - 1);
  for (std::size_t i = 0; i < len; ++i) {
    const auto& r = ranges0[pick(rng)];
    std::uniform_real_distribution<float> dist(r.lo, r.hi);
    float v = dist(rng);
    // Optional: avoid exact zero to prevent inf in reference
    if (v == 0.0f) v = 1.0f;
    arr[i] = static_cast<__fp16>(v);
  }
}

// Reference: 1/x (float) -> half.
static void GenerateReference(const __fp16* input, __fp16* ref, std::size_t len) {
  for (std::size_t i = 0; i < len; ++i) {
    float x = static_cast<float>(input[i]);
    ref[i] = static_cast<__fp16>(1.0f / x);
  }
}

// Optional SNR (provided by project helper).
static float ComputeSNR(const __fp16* out, const __fp16* ref, std::size_t len) {
  return calculate_SNR_hf(out, ref, static_cast<uint32_t>(len));
}

class InvAhfTest : public ::testing::Test {
protected:
  std::vector<__fp16> input_arr;
  std::vector<__fp16> output;
  std::vector<__fp16> ref_output;
  const float tolerance = 0.25f;

  void SetUp() override {
    input_arr.resize(ARR_LEN);
    output.resize(ARR_LEN);
    ref_output.resize(ARR_LEN);
    GenerateInput(input_arr.data(), ARR_LEN);
    GenerateReference(input_arr.data(), ref_output.data(), ARR_LEN);
  }

  // ✅ Avoid __fp16 by-value in host ABI: compare as float.
  void ExpectClose(float got, float expected, std::size_t idx, std::size_t vec_len) {
    float err = std::fabs(expected - got);
    EXPECT_LE(err, tolerance) << "Error at index " << idx
                              << " (vector length = " << vec_len << ")"
                              << "\n input    = " << static_cast<float>(input_arr[idx])
                              << "\n got      = " << got
                              << "\n expected = " << expected
                              << "\n abs_err  = " << err;
  }
};

TEST_F(InvAhfTest, AccuracyAcrossLengths) {
  for (std::size_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(output.begin(), output.end(), static_cast<__fp16>(0));
    qhmath_hvx_inv_ahf(input_arr.data(), output.data(), static_cast<uint32_t>(len));
    for (std::size_t i = 0; i < len; ++i) {
      // Cast __fp16 to float at the call site to avoid by-value __fp16 parameters.
      ExpectClose(static_cast<float>(output[i]),
                  static_cast<float>(ref_output[i]),
                  i, len);
    }
  }
  float snr = ComputeSNR(output.data(), ref_output.data(), ARR_LEN);
  EXPECT_GT(snr, 0.0f) << "SNR should be positive for a correct implementation.";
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
