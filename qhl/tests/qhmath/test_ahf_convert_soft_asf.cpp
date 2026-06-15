#if RUN_ON_HVX == 1

/**=============================================================================
@file
 test_ahf_convert_soft_asf.cpp
@brief
 GoogleTest suite for qhmath_hvx_ahf_convert_soft_asf (soft float → half float)
         — migrated from test_ahf_convert_soft_asf.c.

Legacy behavior retained:
 - 128‑byte aligned buffers
 - Random data in valid half range
 - Reference computed via (__fp16) cast
 - Whole‑buffer equality checks

Modifications for DSP-safe C++:
 - No exceptions used (throws/EXPECT_NO_THROW removed for -fno-exceptions)
 - Hexagon HVX headers included before qhmath_hvx_cvt.h
 - posix_memalign used for aligned allocation
 - Added a zero-size no-op test with sentinels and valid pointers
=============================================================================*/

#if __HEXAGON_ARCH__ >= 68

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

// Keep the same size and types as the legacy C harness. 
static constexpr int kSize = 2560 * 64;  // SIZE from C file
using IN_TYPE  = float;
using OUT_TYPE = __fp16;

// 128-byte aligned allocation helper (portable on Hexagon)
static void* AllocateAligned(std::size_t alignment, std::size_t bytes) {
  void* p = nullptr;
  if (posix_memalign(&p, alignment, bytes) != 0) return nullptr;
  return p;
}

class AhfConvertSoftAsfTest : public ::testing::Test {
protected:
  IN_TYPE*  arg_     = nullptr;
  OUT_TYPE* out_ref_ = nullptr;
  OUT_TYPE* out_test_= nullptr;

  void SetUp() override {
    arg_      = static_cast<IN_TYPE*>(  AllocateAligned(128, sizeof(IN_TYPE)  * kSize) );
    out_ref_  = static_cast<OUT_TYPE*>( AllocateAligned(128, sizeof(OUT_TYPE) * kSize) );
    out_test_ = static_cast<OUT_TYPE*>( AllocateAligned(128, sizeof(OUT_TYPE) * kSize) );

    ASSERT_NE(arg_,      nullptr);
    ASSERT_NE(out_ref_,  nullptr);
    ASSERT_NE(out_test_, nullptr);

    std::memset(out_ref_,  0, sizeof(OUT_TYPE) * kSize);
    std::memset(out_test_, 0, sizeof(OUT_TYPE) * kSize);
  }

  void TearDown() override {
    std::free(arg_);
    std::free(out_ref_);
    std::free(out_test_);
  }

  // Fill input with random values in the valid half-float range. 
  void FillRandom() {
    const float lo = -65504.0f;
    const float hi =  65504.0f;
    std::srand(0);  // deterministic seed
    for (int i = 0; i < kSize; ++i) {
      float r = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
      arg_[i] = lo + (hi - lo) * r;
    }
  }

  // Fill input with a constant value (boundary tests).
  void FillConstant(float value) {
    for (int i = 0; i < kSize; ++i) {
      arg_[i] = value;
    }
  }

  // Compute reference via compiler cast to __fp16 (same as legacy C). 
   void GenerateReference() {
    for (int i = 0; i < kSize; ++i) {
      out_ref_[i] = static_cast<OUT_TYPE>(arg_[i]);
    }
  }

  // Run function under test
  void RunKernel(int size) {
    qhmath_hvx_ahf_convert_soft_asf(arg_, out_test_, static_cast<uint32_t>(size));
  }
};

// Positive / typical flow — random data equals reference
TEST_F(AhfConvertSoftAsfTest, RandomDataMatchesReference) {
  FillRandom();
  GenerateReference();
  RunKernel(kSize);
  for (int i = 0; i < kSize; ++i) {
    EXPECT_EQ(out_ref_[i], out_test_[i]) << "Mismatch at index " << i
                                         << " (input=" << arg_[i] << ")";
  }
}

// Boundary test — minimum representable half value
TEST_F(AhfConvertSoftAsfTest, MinimumValue) {
  const float min_val = -65504.0f;  // half min (finite) 
  FillConstant(min_val);
  GenerateReference();
  RunKernel(kSize);
  for (int i = 0; i < kSize; ++i) {
    EXPECT_EQ(out_ref_[i], out_test_[i]) << "Minimum value mismatch at index " << i;
  }
}

// Boundary test — maximum representable half value
TEST_F(AhfConvertSoftAsfTest, MaximumValue) {
  const float max_val = 65504.0f;   // half max (finite)  
  FillConstant(max_val);
  GenerateReference();
  RunKernel(kSize);
  for (int i = 0; i < kSize; ++i) {
    EXPECT_EQ(out_ref_[i], out_test_[i]) << "Maximum value mismatch at index " << i;
  }
}

// Zero-size no-op — valid pointers, ensure no writes via sentinel
TEST_F(AhfConvertSoftAsfTest, ZeroSizeNoOp) {
  alignas(128) IN_TYPE  in_one  = 0.25f;
  alignas(128) OUT_TYPE out_one = static_cast<OUT_TYPE>(-1.0f); // sentinel

  qhmath_hvx_ahf_convert_soft_asf(&in_one, &out_one, 0);

  // Expect no write since size == 0
  EXPECT_EQ(static_cast<float>(out_one), -1.0f);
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
