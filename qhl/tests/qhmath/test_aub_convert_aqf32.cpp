#if RUN_ON_HVX == 1

/**
 * GoogleTest migration for legacy test_aub_convert_aqf32.c
 * Behavior mirrored:
 *  - Generate arg[j++] = (i << 8) ^ (0xffff & rand());
 *  - uint8 -> qf32 (reference), then qf32 -> uint8 (reference + intrinsic)
 *  - Compare with qhmath_hvx_cmp_ub(...):
 *      returns non-zero on mismatch, zero on match
 *  - Print PASS/FAIL like legacy, and assert in GTest
 */
#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68) && (__HEXAGON_ARCH__ < 79)

#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <cstring>

/* Hexagon SDK / HVX headers (C linkage) */
extern "C" {
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
#include <math.h>
}

/* --- Allocator: use posix_memalign (no size%alignment constraint) --- */
template <typename T>
static T* AlignedAlloc(std::size_t count, std::size_t alignment = 128) {
  void* ptr = nullptr;
  if (posix_memalign(&ptr, alignment, count * sizeof(T)) != 0) {
    return nullptr;
  }
  return static_cast<T*>(ptr);
}

/* --- Input generator: legacy pattern --- */
static void GenerateRandomInput(uint8_t* buf, int size) {
  for (int i = 0, j = 0; i < size; ++i) {
    buf[j++] = static_cast<uint8_t>((i << 8) ^ (0xffff & rand()));
  }
}

/* --- Fixture --- */
class AubConvertAqf32Test : public ::testing::Test {
protected:
  static constexpr int SIZE = 65536 + 100;

  uint8_t* arg_      = nullptr;  // source
  qf32_t*  qf_ref_   = nullptr;  // intermediate qfloat (reference)
  uint8_t* int_ref_  = nullptr;  // dest (reference path)
  uint8_t* int_test_ = nullptr;  // dest (intrinsic path)

  void SetUp() override {
    arg_      = AlignedAlloc<uint8_t>(SIZE);
    qf_ref_   = AlignedAlloc<qf32_t>(SIZE);
    int_ref_  = AlignedAlloc<uint8_t>(SIZE);
    int_test_ = AlignedAlloc<uint8_t>(SIZE);

    ASSERT_NE(arg_, nullptr);
    ASSERT_NE(qf_ref_, nullptr);
    ASSERT_NE(int_ref_, nullptr);
    ASSERT_NE(int_test_, nullptr);

    GenerateRandomInput(arg_, SIZE);
  }

  void TearDown() override {
    free(arg_);
    free(qf_ref_);
    free(int_ref_);
    free(int_test_);
  }

  /* Full conversion chain used by the legacy test */
  void RunFullConversionChain(int size = SIZE) {
    // uint8 -> qf32 (reference)
    qhmath_hvx_aqf32_convert_aub_ref(arg_, qf_ref_, size);
    // qf32 -> uint8 (reference)
    qhmath_hvx_aub_convert_aqf32_ref(qf_ref_, int_ref_, size);
    // qf32 -> uint8 (intrinsic under test)
    qhmath_hvx_aub_convert_aqf32(qf_ref_, int_test_, size);
  }
};

/* --- Null pointer handling: functions are void; ensure no crash --- */
TEST_F(AubConvertAqf32Test, NullPointers) {
  qhmath_hvx_aqf32_convert_aub_ref(nullptr, nullptr, 0);
  qhmath_hvx_aub_convert_aqf32_ref(nullptr, nullptr, 0);
  qhmath_hvx_aub_convert_aqf32(nullptr, nullptr, 0);
  // For zero length, cmp_ub should report zero mismatches (i.e., false).
  EXPECT_FALSE(qhmath_hvx_cmp_ub(nullptr, nullptr, 0, 1));
  SUCCEED();
}

/* --- Zero size: should be a no-op and comparisons succeed --- */
TEST_F(AubConvertAqf32Test, ZeroSize) {
  RunFullConversionChain(0);
  // Zero elements => equal by definition => cmp_ub returns 0 (false).
  EXPECT_FALSE(qhmath_hvx_cmp_ub(int_ref_, int_test_, 0, 1));
  SUCCEED();
}

/* --- Positive / typical flow: match reference and print PASS/FAIL --- */
TEST_F(AubConvertAqf32Test, ConversionMatchesReference) {
  RunFullConversionChain(); // default SIZE

  const bool mismatched = qhmath_hvx_cmp_ub(int_ref_, int_test_, SIZE, 1);
  if (mismatched) {
    std::printf("Conversion: qf32 -> uint8 mismatches with reference implementation, FAIL!\n");
    FAIL() << "qf32 -> uint8 comparison failed (cmp_ub reported mismatches).";
  } else {
    std::printf("Conversion: qf32 -> uint8 matches with reference implementation, PASS!\n");
    SUCCEED();
  }
}

/* --- Boundary case: single element deterministic check --- */
TEST_F(AubConvertAqf32Test, SingleElement) {
  const int singleSize = 1;
  arg_[0] = 0xAB;           // deterministic single element
  RunFullConversionChain(singleSize);
  EXPECT_FALSE(qhmath_hvx_cmp_ub(int_ref_, int_test_, singleSize, 1));
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#else
/* Non-HVX builds: provide a trivial main so the TU compiles cleanly. */
int main() { return 0; }
#endif
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
