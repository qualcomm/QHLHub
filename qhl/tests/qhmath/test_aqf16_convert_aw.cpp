#if RUN_ON_HVX == 1

/**=============================================================================
@file
 test_aqf16_convert_aw_gtest.cpp
@brief
 GoogleTest suite for qhmath_hvx_aqf16_convert_aw (int32_t → qf16_t),
 migrated from the original C harness. Legacy behavior preserved:
  - SIZE constant
  - 128-byte aligned buffers
  - Full-range input pattern and whole-buffer compare (cmp >= 10.0)
=============================================================================*/

#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68) && (__HEXAGON_ARCH__ < 79)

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

// Constants matching the original test. 
constexpr int SIZE = 65536 + 100;
using IN_TYPE  = int32_t;
using QF16_T   = qf16_t;

// 128-byte aligned allocation helper (returns nullptr on failure).
static void* allocate_aligned(std::size_t alignment, std::size_t bytes) {
  void* p = nullptr;
  if (posix_memalign(&p, alignment, bytes) != 0) return nullptr;
  return p;
}

class Aqf16ConvertAwTest : public ::testing::Test {
protected:
  IN_TYPE*  arg    = nullptr;
  QF16_T*   qf_ref = nullptr;
  QF16_T*   qf_test= nullptr;

  void SetUp() override {
    arg     = static_cast<IN_TYPE*>( allocate_aligned(128, sizeof(IN_TYPE) * SIZE) );
    qf_ref  = static_cast<QF16_T*>(  allocate_aligned(128, sizeof(QF16_T)  * SIZE) );
    qf_test = static_cast<QF16_T*>(  allocate_aligned(128, sizeof(QF16_T)  * SIZE) );

    ASSERT_NE(arg,    nullptr);
    ASSERT_NE(qf_ref, nullptr);
    ASSERT_NE(qf_test,nullptr);

    // Fill arg with the repeating pattern -512 … 511 (covers 9-bit mantissa range). 
    int k = -512;
    for (int i = 0; i < SIZE; ++i) {
      arg[i] = static_cast<IN_TYPE>(k);
      ++k;
      if (k == 512) k = -512;
    }

    std::memset(qf_ref,  0, sizeof(QF16_T) * SIZE);
    std::memset(qf_test, 0, sizeof(QF16_T) * SIZE);
  }

  void TearDown() override {
    if (arg)    std::free(arg);
    if (qf_ref) std::free(qf_ref);
    if (qf_test)std::free(qf_test);
  }
};

// Positive case – compare intrinsic against reference (cmp >= 10.0). 
TEST_F(Aqf16ConvertAwTest, ValidConversionMatchesReference) {
  qhmath_hvx_aqf16_convert_aw_ref(arg, qf_ref, SIZE);
  qhmath_hvx_aqf16_convert_aw     (arg, qf_test, SIZE);

  double cmp = qhmath_hvx_cmp_qf16(qf_ref, qf_test, SIZE);
  EXPECT_GE(cmp, 10.0) << "Conversion mismatch: cmp = " << cmp;
}

// Zero-size – treat as no-op: verify outputs remain untouched; DO NOT call cmp with count==0.
TEST_F(Aqf16ConvertAwTest, ZeroSize) {
  // Place sentinels in first few elements.
  for (int i = 0; i < 4; ++i) {
    qf_ref[i]  = static_cast<QF16_T>(0xFFFF);
    qf_test[i] = static_cast<QF16_T>(0xFFFF);
  }

  qhmath_hvx_aqf16_convert_aw_ref(arg, qf_ref, 0);
  qhmath_hvx_aqf16_convert_aw     (arg, qf_test, 0);

  // Ensure no writes occurred for size==0.
  for (int i = 0; i < 4; ++i) {
    EXPECT_EQ(qf_ref[i],  static_cast<QF16_T>(0xFFFF));
    EXPECT_EQ(qf_test[i], static_cast<QF16_T>(0xFFFF));
  }
}

// Optional: tiny HVX-aligned block sanity check (e.g., 64 elements = 128B qf16).
TEST_F(Aqf16ConvertAwTest, SmallHVXAlignedBlock) {
  const int count = 64;
  // Temporarily reuse the existing buffers; operate only on the first 'count' elements.
  // Refill a simple pattern.
  for (int i = 0; i < count; ++i) arg[i] = (i & 1) ? 255 : 0;

  qhmath_hvx_aqf16_convert_aw_ref(arg, qf_ref, count);
  qhmath_hvx_aqf16_convert_aw     (arg, qf_test, count);

  double cmp = qhmath_hvx_cmp_qf16(qf_ref, qf_test, count);
  EXPECT_GE(cmp, 10.0) << "Small HVX-aligned block mismatch: cmp = " << cmp;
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
