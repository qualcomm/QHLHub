#if RUN_ON_HVX == 1

/**=============================================================================
@file
 test_aqf32_convert_ab.cpp
@brief
 GoogleTest suite for qhmath_hvx_aqf32_convert_ab (int8_t → qf32_t),
 migrated from the original C harness. Legacy behavior preserved:
  - SIZE = 65536 + 100
  - 128-byte aligned buffers
  - Random input pattern ((i << 8) ^ (rand() & 0xFFFF))
  - Whole-buffer comparison with cmp ≥ 14.0
=============================================================================*/

#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68) && (__HEXAGON_ARCH__ < 79)

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <memory>
#include <stdlib.h>  // posix_memalign

extern "C" {
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
}

// Matches the original SIZE macro.
constexpr std::size_t kDefaultSize = 65536 + 100;

using IN_TYPE  = int8_t;
// NOTE: qf32_t is defined by headers (Qualcomm packed qfloat32, typedef uint32_t).
using QF32_T   = qf32_t;

/* Fill an array with pseudo-random int8 values following the legacy pattern. */
static void FillRandomData(IN_TYPE* dst, std::size_t size) {
  std::srand(0);  // deterministic seed
  for (std::size_t i = 0; i < size; ++i) {
    int32_t val = (static_cast<int32_t>(i) << 8) ^ (0xffff & std::rand());
    dst[i] = static_cast<IN_TYPE>(val);
  }
}

/* Fixture that allocates aligned buffers once per test */
class Aqf32ConvertABTest : public ::testing::Test {
protected:
  IN_TYPE*  arg_  = nullptr;
  QF32_T*   ref_  = nullptr;
  QF32_T*   test_ = nullptr;

  void SetUp() override {
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&arg_),  128, sizeof(IN_TYPE) * kDefaultSize), 0);
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&ref_),  128, sizeof(QF32_T)  * kDefaultSize), 0);
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&test_), 128, sizeof(QF32_T)  * kDefaultSize), 0);

    FillRandomData(arg_, kDefaultSize);
    std::memset(ref_,  0, sizeof(QF32_T) * kDefaultSize);
    std::memset(test_, 0, sizeof(QF32_T) * kDefaultSize);
  }

  void TearDown() override {
    std::free(arg_);
    std::free(ref_);
    std::free(test_);
  }
};

/* Positive / typical case – compare reference vs HVX implementation (cmp ≥ 14.0). */
TEST_F(Aqf32ConvertABTest, MatchesReference) {
  // Run reference and HVX implementations.
  qhmath_hvx_aqf32_convert_ab_ref(arg_, ref_,  static_cast<int>(kDefaultSize));
  qhmath_hvx_aqf32_convert_ab     (arg_, test_, static_cast<int>(kDefaultSize));

  // Whole-buffer comparison; legacy pass when similarity ≥ 14.0.
  double similarity = qhmath_hvx_cmp_qf32(ref_, test_, static_cast<int>(kDefaultSize));
  EXPECT_GE(similarity, 14.0) << "HVX conversion deviates from reference (similarity = " << similarity << ")";
}

/* Boundary case – zero size: treat as no-op; verify no writes; DO NOT call cmp with count==0. */
TEST(Aqf32ConvertABBoundary, ZeroSizeNoOp) {
  IN_TYPE* arg = nullptr;
  QF32_T*  out = nullptr;

  ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&arg), 128, sizeof(IN_TYPE)), 0);
  ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&out), 128, sizeof(QF32_T)), 0);

  // Seed sentinel to ensure no writes occur when size==0.
  out[0] = static_cast<QF32_T>(0xFFFFFFFFu);

  // Functions should perform no work and not touch memory when size==0.
  qhmath_hvx_aqf32_convert_ab_ref(arg, out, 0);
  qhmath_hvx_aqf32_convert_ab     (arg, out, 0);

  // Validate sentinel remains unchanged.
  EXPECT_EQ(out[0], static_cast<QF32_T>(0xFFFFFFFFu));

  std::free(arg);
  std::free(out);
}

/* Additional typical flow – smaller random size to increase coverage. */
TEST(Aqf32ConvertABTypical, SmallRandomSize) {
  const std::size_t smallSize = 1024; // quick run
  IN_TYPE* arg = nullptr;
  QF32_T*  ref = nullptr;
  QF32_T*  test = nullptr;

  ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&arg), 128, sizeof(IN_TYPE) * smallSize), 0);
  ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&ref), 128, sizeof(QF32_T)  * smallSize), 0);
  ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&test),128, sizeof(QF32_T)  * smallSize), 0);

  FillRandomData(arg, smallSize);
  qhmath_hvx_aqf32_convert_ab_ref(arg, ref,  static_cast<int>(smallSize));
  qhmath_hvx_aqf32_convert_ab    (arg, test, static_cast<int>(smallSize));

  double similarity = qhmath_hvx_cmp_qf32(ref, test, static_cast<int>(smallSize));
  EXPECT_GE(similarity, 14.0);

  std::free(arg);
  std::free(ref);
  std::free(test);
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
