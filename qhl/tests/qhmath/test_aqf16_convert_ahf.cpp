#if RUN_ON_HVX == 1

/**=============================================================================
@file
 test_aqf16_convert_ahf.cpp
@brief
 GoogleTest suite for qhmath_hvx_aqf16_convert_ahf (half → qf16) and
 qhmath_hvx_ahf_convert_aqf16 (qf16 → half), migrated from the C harness.
 Legacy behavior preserved:
  - 128-byte aligned buffers
  - Input pattern: (i << 8) ^ (rand() & 0xFFFF)
  - Round-trip mismatch criterion: (arg[j] - test_dat[j]) >= 1  (directional)
  - Final pass if err_cnt == 0
=============================================================================*/

#if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <stdlib.h>  // posix_memalign

extern "C" {
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
}

// Matches the original SIZE macro.  
static constexpr int SIZE = 65536 + 100;

using IN_TYPE  = __fp16;
using QF16_TYPE = qf16_t;

// 128-byte aligned allocation helper (DSP-safe).
static void* AllocateAligned(std::size_t alignment, std::size_t bytes) {
  void* p = nullptr;
  if (posix_memalign(&p, alignment, bytes) != 0) return nullptr;
  return p;
}

// Test fixture
class Aqf16ConvertAhfTest : public ::testing::Test {
protected:
  IN_TYPE*   arg_      = nullptr;
  IN_TYPE*   test_dat_ = nullptr;
  QF16_TYPE* qf_test_  = nullptr;

  void SetUp() override {
    arg_      = static_cast<IN_TYPE*>(  AllocateAligned(128, sizeof(IN_TYPE)   * SIZE) );
    test_dat_ = static_cast<IN_TYPE*>(  AllocateAligned(128, sizeof(IN_TYPE)   * SIZE) );
    qf_test_  = static_cast<QF16_TYPE*>( AllocateAligned(128, sizeof(QF16_TYPE) * SIZE) );

    ASSERT_NE(arg_,      nullptr);
    ASSERT_NE(test_dat_, nullptr);
    ASSERT_NE(qf_test_,  nullptr);

    std::memset(arg_,      0, sizeof(IN_TYPE)   * SIZE);
    std::memset(test_dat_, 0, sizeof(IN_TYPE)   * SIZE);
    std::memset(qf_test_,  0, sizeof(QF16_TYPE) * SIZE);
  }

  void TearDown() override {
    std::free(arg_);
    std::free(test_dat_);
    std::free(qf_test_);
  }

  // Fill input buffer exactly like the C harness: (i << 8) ^ (rand() & 0xFFFF).  
  void FillInputBuffer() {
    std::srand(0);  // deterministic seed for reproducibility
    for (int i = 0; i < SIZE; ++i) {
      uint32_t rnd = static_cast<uint32_t>(std::rand()) & 0xFFFFu;
      uint32_t val = (static_cast<uint32_t>(i) << 8) ^ rnd;
      // Convert to half through float, mirroring the C harness’ numeric cast.
      arg_[i] = static_cast<IN_TYPE>(static_cast<float>(val));
    }
  }
};

// Round-trip: half → qf16 → half; mismatch if (arg - roundtrip) >= 1 (directional).  
TEST_F(Aqf16ConvertAhfTest, RoundTripConversion) {
  FillInputBuffer();

  // Forward conversion: hfloat → qf16.  
  qhmath_hvx_aqf16_convert_ahf(arg_, qf_test_, SIZE);
  // Reverse conversion: qf16 → hfloat.  
  qhmath_hvx_ahf_convert_aqf16(qf_test_, test_dat_, SIZE);

  int err_cnt = 0;
  for (int i = 0; i < SIZE; ++i) {
    // Legacy C harness criterion: count only when (arg - test_dat) >= 1 (no absolute).  
    float diff = static_cast<float>(arg_[i]) - static_cast<float>(test_dat_[i]);
    if (diff >= 1.0f) {
      ++err_cnt;
    }
  }
  EXPECT_EQ(err_cnt, 0) << "Total mismatches: " << err_cnt;
}

// Boundary extremes: alternate min/max representable fp16 values; expect round-trip < 1.0 difference. 
TEST_F(Aqf16ConvertAhfTest, ExtremeValues) {
  const uint16_t fp16_min_bits = 0xFBFFu; // -65504
  const uint16_t fp16_max_bits = 0x7BFFu; //  65504
  for (int i = 0; i < SIZE; ++i) {
    union { uint16_t u; __fp16 f; } conv;
    conv.u = (i % 2 == 0) ? fp16_min_bits : fp16_max_bits;
    arg_[i] = conv.f;
  }

  qhmath_hvx_aqf16_convert_ahf(arg_, qf_test_, SIZE);
  qhmath_hvx_ahf_convert_aqf16(qf_test_, test_dat_, SIZE);

  for (int i = 0; i < SIZE; ++i) {
    double diff = static_cast<double>(arg_[i]) - static_cast<double>(test_dat_[i]);
    EXPECT_LT(std::fabs(diff), 1.0)
      << "extreme value mismatch at " << i
      << ": original = " << static_cast<double>(arg_[i])
      << ", round-trip = " << static_cast<double>(test_dat_[i]);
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
