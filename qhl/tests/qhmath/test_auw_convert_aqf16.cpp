#if RUN_ON_HVX == 1

/**
 * GoogleTest Migration Notes for test_auw_convert_aqf16.c:
 * (Retained: pattern generation, reference chain, cmp_uw checks, edge cases.)
 */
#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68) && (__HEXAGON_ARCH__ < 79)

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>

#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
#include <math.h>

constexpr size_t SIZE = 65536 + 100;
using IN_TYPE  = uint32_t;
using OUT_TYPE = uint32_t;
using QF_TYPE  = qf16_t;

class ConvertAqf16Test : public ::testing::Test {
protected:
  IN_TYPE*  arg_;
  QF_TYPE*  qf_ref_;
  OUT_TYPE* int_ref_;
  OUT_TYPE* int_test_;

  void SetUp() override {
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&arg_),     128, sizeof(IN_TYPE) * SIZE), 0);
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&qf_ref_),  128, sizeof(QF_TYPE) * SIZE), 0);
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&int_ref_), 128, sizeof(OUT_TYPE) * SIZE), 0);
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&int_test_),128, sizeof(OUT_TYPE) * SIZE), 0);

    // Wrap-around pattern 0..1023 repeated
    uint32_t k = 0;
    for (size_t i = 0; i < SIZE; ++i) {
      arg_[i] = k++;
      if (k == 1024) k = 0;
    }

    // Reference chain
    qhmath_hvx_aqf16_convert_auw_ref(arg_, qf_ref_, SIZE);
    qhmath_hvx_auw_convert_aqf16_ref(qf_ref_, int_ref_, SIZE);
  }

  void TearDown() override {
    free(arg_);
    free(qf_ref_);
    free(int_ref_);
    free(int_test_);
  }
};

/* Positive / typical flow */
TEST_F(ConvertAqf16Test, MatchesReference) {
  qhmath_hvx_auw_convert_aqf16(qf_ref_, int_test_, SIZE);
  // cmp_uw: 0 on match, non-zero on mismatch
  int cmp = qhmath_hvx_cmp_uw(int_ref_, int_test_, SIZE, 1);
  EXPECT_EQ(cmp, 0) << "Conversion qf16 -> uint32 mismatches reference implementation";
}

/* Invalid-input: null pointers with zero size (safe) */
TEST(ConvertAqf16InvalidTest, NullPointersZeroSize) {
  qhmath_hvx_auw_convert_aqf16(nullptr, nullptr, 0);
  SUCCEED();
}

/* Invalid-input: null pointers with non-zero size (defensive death test) */
TEST(ConvertAqf16InvalidTest, NullPointersNonZeroSize) {
#if defined(GTEST_HAS_DEATH_TEST) && GTEST_HAS_DEATH_TEST
  EXPECT_DEATH({ qhmath_hvx_auw_convert_aqf16(nullptr, nullptr, 64); }, ".*");
#else
  qhmath_hvx_auw_convert_aqf16(nullptr, nullptr, 64);
  SUCCEED();
#endif
}

/* Boundary condition: spot-check wrap-around region */
TEST_F(ConvertAqf16Test, WrapAroundPattern) {
  qhmath_hvx_auw_convert_aqf16(qf_ref_, int_test_, SIZE);
  for (size_t idx = 1022; idx <= 1025 && idx < SIZE; ++idx) {
    EXPECT_EQ(int_test_[idx], int_ref_[idx]) << "Mismatch at index " << idx << " (wrap-around region)";
  }
}

/* Parameterized sizes (optional) */
class ConvertAqf16SizeTest : public ::testing::TestWithParam<size_t> {
protected:
  IN_TYPE*  arg_;
  QF_TYPE*  qf_ref_;
  OUT_TYPE* int_ref_;
  OUT_TYPE* int_test_;

  void SetUp() override {
    size_t sz = GetParam();
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&arg_),     128, sizeof(IN_TYPE) * sz), 0);
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&qf_ref_),  128, sizeof(QF_TYPE) * sz), 0);
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&int_ref_), 128, sizeof(OUT_TYPE) * sz), 0);
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&int_test_),128, sizeof(OUT_TYPE) * sz), 0);

    uint32_t k = 0;
    for (size_t i = 0; i < sz; ++i) {
      arg_[i] = k++;
      if (k == 1024) k = 0;
    }
    qhmath_hvx_aqf16_convert_auw_ref(arg_, qf_ref_, sz);
    qhmath_hvx_auw_convert_aqf16_ref(qf_ref_, int_ref_, sz);
  }

  void TearDown() override {
    free(arg_);
    free(qf_ref_);
    free(int_ref_);
    free(int_test_);
  }
};

TEST_P(ConvertAqf16SizeTest, VaryingSizeMatchesReference) {
  size_t sz = GetParam();
  qhmath_hvx_auw_convert_aqf16(qf_ref_, int_test_, sz);
  int cmp = qhmath_hvx_cmp_uw(int_ref_, int_test_, sz, 1);
  EXPECT_EQ(cmp, 0) << "Size " << sz << " conversion mismatch";
}

INSTANTIATE_TEST_SUITE_P(
  SizeVariations,
  ConvertAqf16SizeTest,
  ::testing::Values(1, 16, 256, 1024, 4096, SIZE)
);

/* Explicit main() to mirror legacy .c tests */
int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#else
/* Unsupported architectures: provide a trivial main */
int main() { return 0; }
#endif
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
