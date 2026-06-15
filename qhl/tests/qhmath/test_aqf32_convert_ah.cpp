#if RUN_ON_HVX == 1

/**=============================================================================
@file
 test_aqf32_convert_ah.cpp
@brief
 GoogleTest suite for qhmath_hvx_aqf32_convert_ah (int16_t → qf32_t),
 migrated from the original C harness. Legacy behavior preserved:
  - SIZE = 65536 + 128
  - 128-byte aligned buffers
  - Whole-buffer comparison with cmp >= 22.0
  - Zero-size treated as no-op (no writes)
=============================================================================*/

#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <random>
#include <stdlib.h>  // posix_memalign

extern "C" {
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
}

// Matches the original SIZE macro (C harness).
static constexpr std::size_t kSize = 65536 + 128;  // 

using IN_TYPE  = int16_t;
// NOTE: qf32_t is defined by the headers (Qualcomm packed qfloat32, typedef uint32_t).
using QF32_TYPE = qf32_t;  // 

/* 128-byte aligned allocator: returns nullptr on failure (no exceptions). */
static void* AllocateAligned(std::size_t alignment, std::size_t bytes) {
  void* p = nullptr;
  if (posix_memalign(&p, alignment, bytes) != 0) return nullptr;
  return p;
}

/* Fill input with deterministic pseudo-random data (same pattern used widely in C tests). */
static void FillRandomData(IN_TYPE* buf, std::size_t size) {
  std::mt19937 rng(0xDEADBEEF);
  std::uniform_int_distribution<int> dist(0, 0xFFFF);
  for (std::size_t i = 0; i < size; ++i) {
    buf[i] = static_cast<IN_TYPE>((static_cast<int>(i) << 8) ^ (dist(rng) & 0xFFFF));
  }
}

/* Test fixture */
class Aqf32ConvertAhTest : public ::testing::Test {
protected:
  IN_TYPE*   arg_      = nullptr;
  QF32_TYPE* ref_out_  = nullptr;
  QF32_TYPE* test_out_ = nullptr;

  void SetUp() override {
    arg_      = static_cast<IN_TYPE*>(   AllocateAligned(128, sizeof(IN_TYPE)   * kSize) );
    ref_out_  = static_cast<QF32_TYPE*>( AllocateAligned(128, sizeof(QF32_TYPE) * kSize) );
    test_out_ = static_cast<QF32_TYPE*>( AllocateAligned(128, sizeof(QF32_TYPE) * kSize) );

    ASSERT_NE(arg_,      nullptr);
    ASSERT_NE(ref_out_,  nullptr);
    ASSERT_NE(test_out_, nullptr);

    FillRandomData(arg_, kSize);
    std::memset(ref_out_,  0, sizeof(QF32_TYPE) * kSize);
    std::memset(test_out_, 0, sizeof(QF32_TYPE) * kSize);
  }

  void TearDown() override {
    std::free(arg_);
    std::free(ref_out_);
    std::free(test_out_);
  }
};

/* Positive / typical flow — full size compare; legacy pass if cmp >= 22.0. */
TEST_F(Aqf32ConvertAhTest, FullSizeMatchesReference) {
  // Reference and intrinsic outputs
  qhmath_hvx_aqf32_convert_ah_ref(arg_, ref_out_, static_cast<int>(kSize));
  qhmath_hvx_aqf32_convert_ah     (arg_, test_out_, static_cast<int>(kSize));

  // Whole-buffer comparison (legacy threshold 22.0).  
  double cmp = qhmath_hvx_cmp_qf32(ref_out_, test_out_, static_cast<int>(kSize));
  EXPECT_GE(cmp, 22.0) << "Conversion mismatch: cmp = " << cmp;
}

/* Zero-size — no-op: verify outputs remain untouched; DO NOT call cmp with count == 0. */
TEST_F(Aqf32ConvertAhTest, ZeroSizeNoOp) {
  // Place sentinels in first few elements.
  for (int i = 0; i < 4; ++i) {
    ref_out_[i]  = static_cast<QF32_TYPE>(0xFFFFFFFFu);
    test_out_[i] = static_cast<QF32_TYPE>(0xFFFFFFFFu);
  }

  // size == 0 should not write anything
  qhmath_hvx_aqf32_convert_ah_ref(arg_, ref_out_, 0);
  qhmath_hvx_aqf32_convert_ah     (arg_, test_out_, 0);

  for (int i = 0; i < 4; ++i) {
    EXPECT_EQ(ref_out_[i],  static_cast<QF32_TYPE>(0xFFFFFFFFu));
    EXPECT_EQ(test_out_[i], static_cast<QF32_TYPE>(0xFFFFFFFFu));
  }
}

/* Boundary — single element: compare directly (bit-for-bit), not via aggregate metric. */
TEST(Aqf32ConvertAhBoundary, SingleElementBitExact) {
  // Minimal aligned buffers
  auto* arg     = static_cast<IN_TYPE*>(   AllocateAligned(128, sizeof(IN_TYPE)) );
  auto* ref_out = static_cast<QF32_TYPE*>( AllocateAligned(128, sizeof(QF32_TYPE)) );
  auto* tst_out = static_cast<QF32_TYPE*>( AllocateAligned(128, sizeof(QF32_TYPE)) );

  ASSERT_NE(arg,     nullptr);
  ASSERT_NE(ref_out, nullptr);
  ASSERT_NE(tst_out, nullptr);

  // Deterministic value
  arg[0] = static_cast<IN_TYPE>(0x1234);

  qhmath_hvx_aqf32_convert_ah_ref(arg, ref_out, 1);
  qhmath_hvx_aqf32_convert_ah     (arg, tst_out, 1);

  // Bit-accurate check for the single element
  EXPECT_EQ(ref_out[0], tst_out[0]) << "Single-element conversion mismatch.";

  std::free(arg);
  std::free(ref_out);
  std::free(tst_out);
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
