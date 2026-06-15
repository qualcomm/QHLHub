#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_modexp_af.cpp
 * @brief
 *   GoogleTest conversion for qhmath_hvx_modexp_af accuracy tests (float).
 *
 * @details
 *   - Input ranges and k values replicate the original C test.
 *   - Reference output computed by replacing IEEE-754 float exponent with (k+127),
 *     preserving sign and mantissa (bit-accurate match to original).
 *   - Vector-length sweep 1..ARR_LEN; bit-exact comparison.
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

// Original float ranges
static const RangeF kRanges[] = {
  { -1000.0f, -100.0f },
  {  -100.0f,  100.0f },
  {   100.0f, 1000.0f }
};

// Original k values
static const int32_t kVals[] = { -25, 25 };

static constexpr std::size_t kRangeCount = sizeof(kRanges) / sizeof(kRanges[0]);
static constexpr std::size_t kKCount     = sizeof(kVals)   / sizeof(kVals[0]);

// Bit helpers for float
static inline uint32_t to_bits(float v) {
  uint32_t b; std::memcpy(&b, &v, sizeof(b)); return b;
}
static inline float from_bits(uint32_t b) {
  float v; std::memcpy(&v, &b, sizeof(v)); return v;
}

// Reference: set exponent to (k + 127), keep sign & mantissa
static inline float set_exponent_f(float in, int32_t k) {
  const uint32_t u         = to_bits(in);
  const uint32_t sign_mant = u & 0x807FFFFFu; // sign(31) + mantissa(0..22)
  const uint32_t exp_bits  = static_cast<uint32_t>((k + 127) & 0xFF) << 23;
  const uint32_t v         = sign_mant | exp_bits;
  return from_bits(v);
}
} // namespace

class ModExpAfTest : public ::testing::Test {
protected:
  std::vector<float> in, out;
  std::vector<float> ref0, ref1; // per-k references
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
      in[i] = dist(rng);
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      ref0[i] = set_exponent_f(in[i], kVals[0]);
      ref1[i] = set_exponent_f(in[i], kVals[1]);
    }
  }
};

TEST_F(ModExpAfTest, AccuracyAcrossLengthsAndK) {
  for (std::size_t kidx = 0; kidx < kKCount; ++kidx) {
    const int32_t kval = kVals[kidx];
    const std::vector<float>& ref = (kidx == 0) ? ref0 : ref1;

    for (uint32_t len = 1; len <= ARR_LEN; ++len) {
      std::fill(out.begin(), out.end(), 0.0f);
      int ret = qhmath_hvx_modexp_af(in.data(), out.data(), len, kval);
      ASSERT_EQ(ret, 0) << "qhmath_hvx_modexp_af returned non-zero";

      for (uint32_t i = 0; i < len; ++i) {
        const uint32_t got_bits = to_bits(out[i]);
        const uint32_t ref_bits = to_bits(ref[i]);
        EXPECT_EQ(got_bits, ref_bits)
          << "k=" << kval << " idx=" << i << " len=" << len
          << " in="   << in[i]
          << " ref="  << ref[i]
          << " got="  << out[i];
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


/**
 * GoogleTest wrapper for qhmath_modexp_af
 * Maintains exact API synchronization with qhmath.h:
 *   int32_t qhmath_modexp_af(float_a8_t* input, float_a8_t* output, uint32_t size, int32_t k);
 */
#include "gtest/gtest.h"
#include "qhmath.h"

#include <cstdint>
#include <cstdlib>
#include <algorithm>

#ifndef TEST_DATA_CNT
#define TEST_DATA_CNT 1024
#endif

static const int32_t kExponents[] = { -25, -5, -1, 0, 1, 5, 25 };
static constexpr size_t kExpCount = sizeof(kExponents)/sizeof(kExponents[0]);

static float_a8_t in_data[TEST_DATA_CNT] = {
  -0.0f, 0.0f, 1.0f, 10.0f, 100.0f, 2.0f, 4.0f, 8.0f, 16.0f, 32.0f,
  256.0f, 0.5f, 0.25f, 256.5664f, 987987.122f, 1155.1232456f
};
static float_a8_t ref_data[TEST_DATA_CNT];
static float_a8_t out_data[TEST_DATA_CNT];

typedef union {
  float value;
  struct { unsigned mantissa:23; unsigned exponent:8; unsigned sign:1; };
  unsigned bitval;
} fp_ieee754_t;

static int32_t ok_modexp_af(const float_a8_t* input,
                            float_a8_t* output,
                            int32_t length,
                            int32_t new_exponent) {
  if (length <= 0) return -1;
  int32_t e = new_exponent + 0x7F; // bias
  if (e > 254) return -1;
  if (e < 0)   return -1;
  for (int32_t i = 0; i < length; ++i) {
    fp_ieee754_t x; x.value = static_cast<float>(input[i]);
    (reinterpret_cast<fp_ieee754_t*>(&x))->exponent = static_cast<unsigned>(e);
    output[i] = static_cast<float_a8_t>(x.value);
  }
  return 0;
}

static void prepare_input() {
  const float lo = -9.99e20f, hi = +9.99e20f;
  for (int i = 16; i < TEST_DATA_CNT; ++i) {
    float r = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
    in_data[i] = lo + r * (hi - lo);
  }
}

class ModexpAfTest : public ::testing::Test {
protected:
  void SetUp() override {
    srand(0);
    prepare_input();
    std::fill(std::begin(ref_data), std::end(ref_data), static_cast<float_a8_t>(0.0f));
    std::fill(std::begin(out_data), std::end(out_data), static_cast<float_a8_t>(0.0f));
  }
};

TEST_F(ModexpAfTest, InvalidInputs) {
  EXPECT_EQ(qhmath_modexp_af(nullptr, out_data, TEST_DATA_CNT, 0), -1);
  EXPECT_EQ(qhmath_modexp_af(in_data, nullptr, TEST_DATA_CNT, 0), -1);
  EXPECT_EQ(qhmath_modexp_af(nullptr, nullptr, TEST_DATA_CNT, 0), -1);
  EXPECT_EQ(qhmath_modexp_af(in_data, out_data, 0u, 0), -1);
}

TEST_F(ModexpAfTest, SizesAndExponents) {
  const int sizes[] = {1, 16, 64, 256, TEST_DATA_CNT};
  for (size_t ei = 0; ei < kExpCount; ++ei) {
    const int32_t k = kExponents[ei];
    for (int sz : sizes) {
      ASSERT_EQ(ok_modexp_af(in_data, ref_data, sz, k), 0);
      ASSERT_EQ(qhmath_modexp_af(in_data, out_data, static_cast<uint32_t>(sz), k), 0);
      for (int i = 0; i < sz; ++i) {
        EXPECT_EQ(out_data[i], ref_data[i]) << "i=" << i << ", size=" << sz << ", k=" << k;
      }
    }
  }
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
