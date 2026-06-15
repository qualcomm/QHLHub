#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_modexp_ahf.cpp
 * @brief
 *   GoogleTest conversion for qhmath_hvx_modexp_ahf accuracy tests (half float).
 *
 * @details
 *   - Input ranges and k values replicate the original C test.
 *   - Reference output computed by replacing IEEE-754 half exponent with (k+15),
 *     preserving sign and mantissa (bit-accurate match to original).
 *   - Uses only bits/pointers for __fp16 to avoid ABI restrictions (no __fp16
 *     by-value in function args/returns).
 *   - Vector-length sweep 1..ARR_LEN; bit-exact comparison (uint16_t).
 *   - DSP architecture guard and main() preserved.
 *=============================================================================
 */
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cstdint>
#include <cstring>
#include <random>
#include <algorithm>
#include <vector>

extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
}

#ifndef ARR_LEN
static constexpr std::size_t ARR_LEN = 256;
#endif

namespace {
struct RangeF { float lo; float hi; };

// Original half-float ranges
static const RangeF kRanges[] = {
  { -1000.0f, -100.0f },
  {  -100.0f,  100.0f },
  {   100.0f, 1000.0f }
};

// Original k values
static const int32_t kVals[] = { -5, 5 };

static constexpr std::size_t kRangeCount = sizeof(kRanges) / sizeof(kRanges[0]);
static constexpr std::size_t kKCount     = sizeof(kVals)   / sizeof(kVals[0]);

// __fp16 <-> bits helpers (pointer-based; no __fp16 by-value in signatures/returns)
static inline uint16_t to_bits(const __fp16* v) {
  uint16_t b; std::memcpy(&b, v, sizeof(b)); return b;
}
static inline void from_bits(uint16_t b, __fp16* out) {
  std::memcpy(out, &b, sizeof(b));
}

// Reference: set exponent to (k + 15), keep sign & mantissa
static inline uint16_t set_exponent_hf_bits(uint16_t in_bits, int32_t k) {
  const uint16_t sign     = in_bits & 0x8000u;                // bit 15
  const uint16_t mantissa = in_bits & 0x03FFu;                // bits 0..9
  const uint16_t exp_bits = static_cast<uint16_t>(((k + 15) & 0x1Fu) << 10); // bits 10..14
  return static_cast<uint16_t>(sign | exp_bits | mantissa);
}
} // namespace

class ModExpAhfTest : public ::testing::Test {
protected:
  std::vector<__fp16> in, out, ref0, ref1;
  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    in.resize(ARR_LEN);
    out.resize(ARR_LEN);
    ref0.resize(ARR_LEN);
    ref1.resize(ARR_LEN);
    GenerateInputs();
    GenerateReference();
  }

  void GenerateInputs() {
    std::uniform_int_distribution<std::size_t> pick(0, kRangeCount - 1);
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      const RangeF& r = kRanges[pick(rng)];
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      const float v = dist(rng);
      in[i] = static_cast<__fp16>(v);
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      const uint16_t inb = to_bits(&in[i]);
      const uint16_t r0b = set_exponent_hf_bits(inb, kVals[0]);
      const uint16_t r1b = set_exponent_hf_bits(inb, kVals[1]);
      from_bits(r0b, &ref0[i]);
      from_bits(r1b, &ref1[i]);
    }
  }
};

TEST_F(ModExpAhfTest, AccuracyAcrossLengthsAndK) {
  for (std::size_t kidx = 0; kidx < kKCount; ++kidx) {
    const int32_t kval = kVals[kidx];
    const std::vector<__fp16>& ref = (kidx == 0) ? ref0 : ref1;

    for (uint32_t len = 1; len <= ARR_LEN; ++len) {
      std::fill(out.begin(), out.end(), static_cast<__fp16>(0));
      int ret = qhmath_hvx_modexp_ahf(in.data(), out.data(), len, kval);
      ASSERT_EQ(ret, 0) << "qhmath_hvx_modexp_ahf returned non-zero";

      for (uint32_t i = 0; i < len; ++i) {
        const uint16_t got_bits = to_bits(&out[i]);
        const uint16_t ref_bits = to_bits(&ref[i]);
        EXPECT_EQ(got_bits, ref_bits)
          << "k=" << kval << " idx=" << i << " len=" << len
          << " in="  << static_cast<float>(in[i])
          << " ref=" << static_cast<float>(ref[i])
          << " got=" << static_cast<float>(out[i]);
      }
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
