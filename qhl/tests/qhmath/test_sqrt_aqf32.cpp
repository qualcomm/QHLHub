#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_sqrt_aqf32.cpp
 * @brief
 *   GoogleTest wrapper for qhmath_hvx_sqrt_aqf32 accuracy & invalid-input tests.
 *
 * @details
 *   - Input ranges: wide scientific ranges from the original .c (float domain).
 *   - Converts input/output between float and qf32 using HVX helpers,
 *     mirroring the original test.
 *   - Vector-length sweep 1..ARR_LEN; relative percent tolerance = 0.001%.
 *   - Skips checks when the computed relative error is not finite (NaN/inf),
 *     matching original C behavior where NaN never triggered failure.
 *   - DSP architecture guard and main() preserved.
 *=============================================================================
 */
#if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79

#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <algorithm>

extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
#include "hvx_internal.h"
}

#ifndef ARR_LEN
static constexpr std::size_t ARR_LEN = 256;
#endif

namespace {
struct RangeF { float lo; float hi; };

// From the original C test (ranges0).  // turn20search3
static const RangeF kRanges[] = {
  {1.0e-38f, 1.175494351e-38f},
  {1.0e-37f, 2.0e-37f}, {1.0e-35f, 2.0e-35f}, {1.0e-30f, 2.0e-30f},
  {1.0e-25f, 2.0e-25f}, {1.0e-20f, 2.0e-20f}, {1.0e-15f, 2.0e-15f},
  {1.0e-10f, 2.0e-10f}, {1.0e-05f, 2.0e-05f}, {1.0e-01f, 2.0e-01f},
  {1.0e+00f, 2.0e+00f}, {1.0e+05f, 2.0e+05f}, {1.0e+10f, 2.0e+10f},
  {1.0e+15f, 2.0e+15f}, {1.0e+20f, 2.0e+20f}, {1.0e+25f, 2.0e+25f},
  {1.0e+30f, 2.0e+30f}, {1.0e+35f, 2.0e+35f}, {1.0e+37f, 2.0e+37f},
  {2.0e+38f, 2.55211754908e+38f},
};
static constexpr std::size_t kRangeCount = sizeof(kRanges)/sizeof(kRanges[0]);

static constexpr float kRelTolerancePercent = 0.001f;  // turn20search3
} // namespace

// qf32 conversion helpers (mirroring original C test).  // turn20search3
static float convert_qf32_to_float_helper(qf32_t qf) {
  uint32_t __attribute__((aligned(128))) temp_in[32];
  float    __attribute__((aligned(128))) temp_out[32];
  temp_in[0] = *(unsigned int*)&qf;
  HVX_Vector in  = *(HVX_Vector*)temp_in;
  HVX_Vector out = Q6_Vsf_equals_Vqf32(in);
  *(HVX_Vector*)temp_out = out;
  return temp_out[0];
}
static qf32_t convert_float_to_qf32_helper(float sf) {
  uint32_t __attribute__((aligned(128))) temp_in[32];
  qf32_t   __attribute__((aligned(128))) temp_out[32];
  temp_in[0] = *(unsigned int*)&sf;
  HVX_Vector in  = *(HVX_Vector*)temp_in;
  HVX_Vector out = Q6_Vqf32_vadd_VsfVsf(in, Q6_V_vzero());
  *(HVX_Vector*)temp_out = out;
  return temp_out[0];
}
static void convert_qf32_to_float(const qf32_t* in, float* out) {
  for (std::size_t i = 0; i < ARR_LEN; ++i) out[i] = convert_qf32_to_float_helper(in[i]);
}
static void convert_float_to_qf32(const float* in, qf32_t* out) {
  for (std::size_t i = 0; i < ARR_LEN; ++i) out[i] = convert_float_to_qf32_helper(in[i]);
}

class SqrtAqf32Test : public ::testing::Test {
protected:
  std::vector<float>  in_sf, ref_sf, out_sf;
  std::vector<qf32_t> in_qf32, out_qf32;
  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    in_sf.resize(ARR_LEN);
    ref_sf.resize(ARR_LEN);
    out_sf.resize(ARR_LEN);
    in_qf32.resize(ARR_LEN);
    out_qf32.resize(ARR_LEN);
    GenerateInputs();
    GenerateReference();
    convert_float_to_qf32(in_sf.data(), in_qf32.data());
  }

  void GenerateInputs() {
    std::uniform_int_distribution<std::size_t> pick(0, kRangeCount - 1);
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      const RangeF& r = kRanges[pick(rng)];
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      in_sf[i] = dist(rng);
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      ref_sf[i] = std::sqrt(in_sf[i]);
    }
  }
};

TEST_F(SqrtAqf32Test, InvalidInputsMatrix) {
  struct Case { qf32_t* in; qf32_t* out; uint32_t len; int expect; };
  // Mirrors the original invalid-input cases.  // turn20search3
  Case cases[] = {
    { in_qf32.data(), out_qf32.data(), 0,      -1 },
    { in_qf32.data(), nullptr,         ARR_LEN, -1 },
    { in_qf32.data(), nullptr,         0,      -1 },
    { nullptr,        out_qf32.data(), ARR_LEN, -1 },
    { nullptr,        out_qf32.data(), 0,      -1 },
    { nullptr,        nullptr,         ARR_LEN, -1 },
    { nullptr,        nullptr,         0,      -1 },
    { in_qf32.data(), out_qf32.data(), ARR_LEN,  0 },
  };
  for (const auto& c : cases) {
    int ret = qhmath_hvx_sqrt_aqf32(c.in, c.out, c.len);
    EXPECT_EQ(ret, c.expect)
      << "Invalid case failed: in=" << static_cast<const void*>(c.in)
      << " out=" << static_cast<const void*>(c.out)
      << " len=" << c.len;
  }
}

TEST_F(SqrtAqf32Test, AccuracyAcrossLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(out_qf32.begin(), out_qf32.end(), qf32_t{});
    int ret = qhmath_hvx_sqrt_aqf32(in_qf32.data(), out_qf32.data(), len);
    ASSERT_EQ(ret, 0);

    convert_qf32_to_float(out_qf32.data(), out_sf.data());

    for (uint32_t i = 0; i < len; ++i) {
      const float r  = ref_sf[i];
      const float g  = out_sf[i];
      const float er = r - g;
      const float rel_pct = (r != 0.0f) ? std::fabs(er / r) * 100.0f : NAN;

      // Skip non-finite (NaN/inf) relative errors to match original C behavior.
      if (!std::isfinite(rel_pct)) {
        SCOPED_TRACE(::testing::Message()
          << "idx=" << i << " len=" << len
          << " in=" << in_sf[i] << " ref=" << r << " got=" << g
          << " rel%=" << rel_pct << " (skipped)");
        continue;
      }

      EXPECT_LE(rel_pct, kRelTolerancePercent)
        << "idx=" << i << " len=" << len
        << " in=" << in_sf[i]
        << " got=" << g << " ref=" << r
        << " rel%=" << rel_pct;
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

#else

int main() { return 0; }

#endif // RUN_ON_HVX == 1
