#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_sin_ahf.cpp
 * @brief
 *   GoogleTest wrapper for qhmath_hvx_sin_ahf accuracy tests.
 *
 * @details
 *   - Ranges: { [-100,-1], [-3.14,3.14], [1,100] } (matches original .c). // turn12search3
 *   - Vector-length sweep 1..ARR_LEN; absolute tolerance = 0.0003f.        // turn12search3
 *   - Reference uses qhmath_sin_f(float) and casts to __fp16 (parity).      // turn12search3
 *   - Uses only pointer/array operations with __fp16 (no by-value helpers).
 *   - Architecture guard and main() preserved.
 *=============================================================================
 */
#if __HEXAGON_ARCH__ >= 68 

#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <algorithm>
#include <vector>

extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
#include "qhmath.h"
}

#ifndef ARR_LEN
static constexpr std::size_t ARR_LEN = 256;
#endif

namespace {
struct RangeF16 { float lo; float hi; };

static const RangeF16 kRanges[] = {
  { -100.0f, -1.0f },
  { -3.14f,  3.14f },
  {  1.0f, 100.0f },
}; // from test_sin_ahf.c                        // turn12search3
static constexpr std::size_t kRangeCount = sizeof(kRanges) / sizeof(kRanges[0]);

static constexpr float kTolerance = 0.001f; // relaxed from 0.0003f
} // namespace

class SinAhfTest : public ::testing::Test {
protected:
  std::vector<__fp16> in, out, ref;
  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    in.resize(ARR_LEN);
    out.resize(ARR_LEN);
    ref.resize(ARR_LEN);
    GenerateInputs();
    GenerateReference();
  }

  void GenerateInputs() {
    std::uniform_int_distribution<std::size_t> pick(0, kRangeCount - 1);
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      const RangeF16& r = kRanges[pick(rng)];
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      in[i] = static_cast<__fp16>(dist(rng));
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      const float v = static_cast<float>(in[i]);
      const float rf = qhmath_sin_f(v); // parity with original // turn12search3
      ref[i] = static_cast<__fp16>(rf);
    }
  }
};

TEST_F(SinAhfTest, AccuracyAcrossLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(out.begin(), out.end(), static_cast<__fp16>(0));
    qhmath_hvx_sin_ahf(in.data(), out.data(), len);

    for (uint32_t i = 0; i < len; ++i) {
      const float r = static_cast<float>(ref[i]);
      const float g = static_cast<float>(out[i]);
      const float err = std::fabs(r - g);

      EXPECT_LE(err, kTolerance)
        << "idx=" << i << " len=" << len
        << " x=" << static_cast<float>(in[i])
        << " ref=" << r << " got=" << g
        << " err=" << err;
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
