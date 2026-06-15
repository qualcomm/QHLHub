#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_inv_aqf32.cpp
 * @brief
 *   GoogleTest conversion for qhmath_hvx_inv_aqf32 accuracy and invalid-input tests.
 *
 * @details
 *   - Random input across ranges; reference 1/x; conversion to/from QF32.
 *   - Vector-length sweep 1..ARR_LEN; zero-length guard.
 *   - Uses range_float_t with {lo, hi} fields from project headers.
 *=============================================================================
 */
#if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79

#include <gtest/gtest.h>
#include <cstring>
#include <cstdlib>
#include <cmath>
#include <random>

extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
#include "hexagon_types.h"
}

namespace {
constexpr float kTolerance = 0.05f;

// Generate random floats in provided ranges (lo/hi), deterministic.
static void GenerateRandomInput(float* arr, size_t len,
                                const range_float_t* ranges, size_t range_cnt) {
  std::mt19937 rng(0xDEADBEEF);
  std::uniform_int_distribution<size_t> pick(0, range_cnt - 1);
  for (size_t i = 0; i < len; ++i) {
    const range_float_t& r = ranges[pick(rng)];
    std::uniform_real_distribution<float> dist(r.lo, r.hi);
    float v = dist(rng);
    if (v == 0.0f) v = 1.0f; // avoid exact zero for 1/x
    arr[i] = v;
  }
}

// Reference: 1/x
static void GenerateReference(const float* in, float* ref, size_t len) {
  for (size_t i = 0; i < len; ++i) {
    ref[i] = 1.0f / in[i];
  }
}

// Conversion helpers (as in legacy)
static float convert_qf32_to_float_helper(qf32_t qf) {
  uint32_t __attribute__((aligned(128))) temp_in[32];
  float    __attribute__((aligned(128))) temp_out[32];
  temp_in[0] = *reinterpret_cast<uint32_t*>(&qf);
  HVX_Vector in  = *reinterpret_cast<HVX_Vector*>(temp_in);
  HVX_Vector out = Q6_Vsf_equals_Vqf32(in);
  *reinterpret_cast<HVX_Vector*>(temp_out) = out;
  return temp_out[0];
}
static qf32_t convert_float_to_qf32_helper(float sf) {
  uint32_t __attribute__((aligned(128))) temp_in[32];
  qf32_t   __attribute__((aligned(128))) temp_out[32];
  temp_in[0] = *reinterpret_cast<uint32_t*>(&sf);
  HVX_Vector in  = *reinterpret_cast<HVX_Vector*>(temp_in);
  HVX_Vector out = Q6_Vqf32_vadd_VsfVsf(in, Q6_V_vzero());
  *reinterpret_cast<HVX_Vector*>(temp_out) = out;
  return temp_out[0];
}
// Bulk conversions
static void ConvertQf32ToFloat(const qf32_t* in, float* out, size_t len) {
  for (size_t i = 0; i < len; ++i) out[i] = convert_qf32_to_float_helper(in[i]);
}
static void ConvertFloatToQf32(const float* in, qf32_t* out, size_t len) {
  for (size_t i = 0; i < len; ++i) out[i] = convert_float_to_qf32_helper(in[i]);
}

// Fixture
class InvAqf32Test : public ::testing::Test {
protected:
  void SetUp() override {
    static const range_float_t ranges0[] = {
      { -1000.0f, -100.0f },
      {  -100.0f,  100.0f },
      {   100.0f, 1000.0f }
    };
    constexpr size_t kRangeCnt = sizeof(ranges0) / sizeof(ranges0[0]);

    GenerateRandomInput(input_arr_, ARR_LEN, ranges0, kRangeCnt);
    GenerateReference(input_arr_, ref_output_, ARR_LEN);
    ConvertFloatToQf32(input_arr_, input_arr_qf32_, ARR_LEN);
  }

  alignas(128) float   input_arr_[ARR_LEN];
  alignas(128) float   output_[ARR_LEN];
  alignas(128) float   ref_output_[ARR_LEN];
  alignas(128) uint32_t input_arr_qf32_[ARR_LEN];
  alignas(128) uint32_t output_qf32_[ARR_LEN];
};

TEST_F(InvAqf32Test, ValidLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::memset(output_qf32_, 0, sizeof(output_qf32_));
    qhmath_hvx_inv_aqf32(input_arr_qf32_, output_qf32_, len);
    ConvertQf32ToFloat(output_qf32_, output_, len);
    for (uint32_t i = 0; i < len; ++i) {
      EXPECT_NEAR(ref_output_[i], output_[i], kTolerance)
        << "Mismatch at index " << i << " for length " << len
        << "\n input  = " << input_arr_[i]
        << "\n got    = " << output_[i]
        << "\n expect = " << ref_output_[i];
    }
  }
}

TEST_F(InvAqf32Test, ZeroLength) {
  EXPECT_NO_FATAL_FAILURE(qhmath_hvx_inv_aqf32(input_arr_qf32_, output_qf32_, 0u));
}

TEST_F(InvAqf32Test, NullInputPointer) {
  EXPECT_NO_FATAL_FAILURE(qhmath_hvx_inv_aqf32(nullptr, output_qf32_, ARR_LEN));
}

TEST_F(InvAqf32Test, NullOutputPointer) {
  EXPECT_NO_FATAL_FAILURE(qhmath_hvx_inv_aqf32(input_arr_qf32_, nullptr, ARR_LEN));
}

TEST_F(InvAqf32Test, NullBothPointersZeroSize) {
  EXPECT_NO_FATAL_FAILURE(qhmath_hvx_inv_aqf32(nullptr, nullptr, 0u));
}
} // namespace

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
