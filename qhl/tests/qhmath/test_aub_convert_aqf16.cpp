#if RUN_ON_HVX == 1

/**
 * GoogleTest Migration Notes for test_aub_convert_aqf16.c:
 * Original logic tested qhmath_hvx_aub_convert_aqf16 (and its reference)
 * with:
 *  - Positive case: conversion of a full range of qf16 values to uint8.
 *  - Typical flow: input array cycles through -1024..1023.
 *  - Boundary checks: SIZE = 65536+100 elements.
 */
#include <gtest/gtest.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <algorithm>  // for std::fill

#if __HEXAGON_ARCH__ >= 68
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"

/* Helper to fill the input buffer with the cyclic range -1024..1023 */
static void FillInputRange(uint8_t *buf, int size) {
  int k = -1024;
  for (int i = 0; i < size; ++i) {
    buf[i] = static_cast<uint8_t>(k);
    ++k;
    if (k == 1024) k = -1024;
  }
}

/* Test fixture handling allocation, initialization and cleanup */
class AubConvertAqf16Test : public ::testing::Test {
protected:
  static constexpr int SIZE = 65536 + 100; // matches original macro
  qf16_t  *qf_ref  = nullptr;
  uint8_t *int_ref = nullptr;
  uint8_t *int_test= nullptr;
  uint8_t *arg     = nullptr;

  static void* AlignedAlloc(size_t bytes, size_t alignment = 128) {
    void* p = nullptr;
    if (posix_memalign(&p, alignment, bytes) != 0) return nullptr;
    return p;
  }

  void SetUp() override {
    arg      = static_cast<uint8_t*>(AlignedAlloc(sizeof(uint8_t) * SIZE));
    qf_ref   = static_cast<qf16_t *>(AlignedAlloc(sizeof(qf16_t)  * SIZE));
    int_ref  = static_cast<uint8_t*>(AlignedAlloc(sizeof(uint8_t) * SIZE));
    int_test = static_cast<uint8_t*>(AlignedAlloc(sizeof(uint8_t) * SIZE));

    ASSERT_NE(arg,      nullptr);
    ASSERT_NE(qf_ref,   nullptr);
    ASSERT_NE(int_ref,  nullptr);
    ASSERT_NE(int_test, nullptr);

    FillInputRange(arg, SIZE);
    // Generate Qfloat16 reference data from the raw input (uint8 -> qf16)
    qhmath_hvx_aqf16_convert_aub_ref(arg, qf_ref, SIZE);
  }

  void TearDown() override {
    free(arg);
    free(qf_ref);
    free(int_ref);
    free(int_test);
  }
};

/* Positive / typical flow test: the intrinsic conversion must match the reference */
TEST_F(AubConvertAqf16Test, IntrinsicMatchesReference) {
  // Reference conversion (qf16 -> uint8)
  qhmath_hvx_aub_convert_aqf16_ref(qf_ref, int_ref, SIZE);
  // Intrinsic implementation
  qhmath_hvx_aub_convert_aqf16(qf_ref, int_test, SIZE);
  // qhmath_hvx_cmp_ub returns non‑zero on mismatch, so we expect zero (false)
  EXPECT_FALSE(qhmath_hvx_cmp_ub(int_ref, int_test, SIZE, 1))
      << "Intrinsic conversion qf16->uint8 differs from reference implementation.";
}

/* Invalid‑input test: passing nullptr should not crash (implementation‑defined behavior) */
TEST_F(AubConvertAqf16Test, HandlesNullPointersGracefully) {
  qhmath_hvx_aub_convert_aqf16(nullptr, nullptr, 0);
  qhmath_hvx_aub_convert_aqf16_ref(nullptr, nullptr, 0);
  SUCCEED();
}

/* Boundary test: zero size should be a no‑op and not modify output buffers */
TEST_F(AubConvertAqf16Test, ZeroSizeDoesNothing) {
  // Pre‑fill output buffers with a known pattern
  std::fill(int_ref,  int_ref  + SIZE, static_cast<uint8_t>(0xAA));
  std::fill(int_test, int_test + SIZE, static_cast<uint8_t>(0xAA));
  qhmath_hvx_aub_convert_aqf16_ref(qf_ref, int_ref, 0);
  qhmath_hvx_aub_convert_aqf16(qf_ref,  int_test, 0);
  for (int i = 0; i < SIZE; ++i) {
    EXPECT_EQ(int_ref[i],  0xAA);
    EXPECT_EQ(int_test[i], 0xAA);
  }
}

#else // Unsupported architecture
TEST(UnsupportedArch, PrintsMessage) {
  // Simply test that we can compile and run on unsupported architecture
  // The message will be printed to stdout but we don't need to capture it
  printf("Not supported!\n");
  SUCCEED() << "Test runs on unsupported architecture";
}
#endif // __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
