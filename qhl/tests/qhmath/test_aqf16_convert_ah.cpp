#if RUN_ON_HVX == 1

/**=============================================================================
@file
 test_aqf16_convert_ah.cpp
@brief
 GoogleTest suite for qhmath_hvx_aqf16_convert_ah (int16_t → qf16_t),
 migrated from the original C harness while preserving its behavior:

 - 128-byte aligned buffers
 - Input pattern covering the 9-bit mantissa range
 - Reference vs. intrinsic comparison using qhmath_hvx_cmp_qf16
 - PASS when cmp >= 10.0 (legacy threshold)

=============================================================================*/

#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <stdlib.h>  // posix_memalign

extern "C" {
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
}

// matches the original SIZE macro from the C harness  
constexpr int kSize = 65536 + 100;
using IN_TYPE  = int16_t;
using QF16_TYPE = qf16_t;

// 128‑byte aligned allocator: returns nullptr on failure (no gtest macros here)
static void* AllocateAligned(std::size_t alignment, std::size_t bytes) {
  void* p = nullptr;
  // posix_memalign returns 0 on success
  if (posix_memalign(&p, alignment, bytes) != 0) return nullptr;
  return p;
}

// Fills the input buffer with the legacy cyclic pattern −512..+511  
static void FillLegacyPattern(IN_TYPE* buf, int size) {
  int k = -512;
  for (int i = 0; i < size; ++i) {
    buf[i] = static_cast<IN_TYPE>(k);
    ++k;
    if (k == 512) k = -512;
  }
}

// Positive / typical flow test — mirrors the original C harness
TEST(Aqf16ConvertAhTest, MatchesReferenceImplementation) {
  // Allocate aligned buffers
  auto* arg    = static_cast<IN_TYPE*>(  AllocateAligned(128, sizeof(IN_TYPE)  * kSize) );
  auto* qf_ref = static_cast<QF16_TYPE*>(AllocateAligned(128, sizeof(QF16_TYPE) * kSize));
  auto* qf_test= static_cast<QF16_TYPE*>(AllocateAligned(128, sizeof(QF16_TYPE) * kSize));

  ASSERT_NE(arg,    nullptr);
  ASSERT_NE(qf_ref, nullptr);
  ASSERT_NE(qf_test,nullptr);

  FillLegacyPattern(arg, kSize);
  std::memset(qf_ref,  0, sizeof(QF16_TYPE) * kSize);
  std::memset(qf_test, 0, sizeof(QF16_TYPE) * kSize);

  // Run reference and intrinsic implementations  
  qhmath_hvx_aqf16_convert_ah_ref(arg, qf_ref, kSize);
  qhmath_hvx_aqf16_convert_ah(arg,     qf_test, kSize);

  // Compare; legacy PASS threshold is cmp >= 10.0  
  double cmp = qhmath_hvx_cmp_qf16(qf_ref, qf_test, kSize);
  EXPECT_GE(cmp, 10.0) << "Conversion mismatch: cmp=" << cmp;

  std::free(arg);
  std::free(qf_ref);
  std::free(qf_test);
}

// Zero-size no-op (DSP-safe): valid pointers, no writes, metric over 0 elements is trivially satisfied
TEST(Aqf16ConvertAhTest, ZeroSizeNoOp) {
  auto* arg    = static_cast<IN_TYPE*>(  AllocateAligned(128, sizeof(IN_TYPE)  * kSize) );
  auto* qf_out = static_cast<QF16_TYPE*>(AllocateAligned(128, sizeof(QF16_TYPE) * kSize));
  ASSERT_NE(arg,    nullptr);
  ASSERT_NE(qf_out, nullptr);

  // Seed a small region with sentinel to verify no write
  for (int i = 0; i < 4; ++i) qf_out[i] = static_cast<QF16_TYPE>(0xFFFF);

  FillLegacyPattern(arg, kSize);
  qhmath_hvx_aqf16_convert_ah(arg, qf_out, 0);

  for (int i = 0; i < 4; ++i) {
    EXPECT_EQ(qf_out[i], static_cast<QF16_TYPE>(0xFFFF));
  }

  std::free(arg);
  std::free(qf_out);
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
