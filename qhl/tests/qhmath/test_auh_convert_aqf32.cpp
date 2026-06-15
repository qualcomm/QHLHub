#if RUN_ON_HVX == 1

/**
 * GoogleTest Migration Notes for test_auh_convert_aqf32.c
 * (Retained: data fill, qf32 reference chain, cmp_uh checks, edge cases.)
 */
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <cstring>

#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"

#if __HEXAGON_ARCH__ >= 68

class AuHConvertAqf32Test : public ::testing::Test {
protected:
  static constexpr int SIZE = 65536 + 128;
  using IN_TYPE  = uint16_t;
  using OUT_TYPE = uint16_t;

  IN_TYPE*  arg_;
  qf32_t*   qf_ref_;
  OUT_TYPE* int_ref_;
  OUT_TYPE* int_test_;

  template <typename T>
  T* AlignedAlloc(std::size_t count) {
    void* ptr = nullptr;
    int rc = posix_memalign(&ptr, 128, count * sizeof(T));
    if (rc != 0) return nullptr;
    return static_cast<T*>(ptr);
  }

  void FillInput() {
    for (int i = 0, j = 0; i < SIZE; ++i) {
      arg_[j++] = static_cast<IN_TYPE>((i << 8) ^ (0xffff & std::rand()));
    }
  }

  void GenerateReference() {
    qhmath_hvx_aqf32_convert_auh_ref(arg_, qf_ref_, SIZE);
    qhmath_hvx_auh_convert_aqf32_ref(qf_ref_, int_ref_, SIZE);
  }

  void SetUp() override {
    std::srand(0);
    arg_      = AlignedAlloc<IN_TYPE>(SIZE);
    qf_ref_   = AlignedAlloc<qf32_t>(SIZE);
    int_ref_  = AlignedAlloc<OUT_TYPE>(SIZE);
    int_test_ = AlignedAlloc<OUT_TYPE>(SIZE);

    ASSERT_NE(arg_, nullptr);
    ASSERT_NE(qf_ref_, nullptr);
    ASSERT_NE(int_ref_, nullptr);
    ASSERT_NE(int_test_, nullptr);

    FillInput();
    GenerateReference();
    qhmath_hvx_auh_convert_aqf32(qf_ref_, int_test_, SIZE);
  }

  void TearDown() override {
    std::free(arg_);
    std::free(qf_ref_);
    std::free(int_ref_);
    std::free(int_test_);
  }
};

/* Positive / typical flow */
TEST_F(AuHConvertAqf32Test, MatchesReference) {
  // cmp_uh returns non-zero on mismatch, zero on perfect match
  int cmp = qhmath_hvx_cmp_uh(int_ref_, int_test_, SIZE, 1);
  EXPECT_EQ(cmp, 0) << "Conversion qf32 -> uint16 mismatches reference implementation";
}

/* Zero-length conversion */
TEST_F(AuHConvertAqf32Test, ZeroLengthDoesNotCrash) {
  qhmath_hvx_auh_convert_aqf32(qf_ref_, int_test_, 0);
  int cmp = qhmath_hvx_cmp_uh(int_ref_, int_test_, 0, 1);
  EXPECT_EQ(cmp, 0);
}

/* Null pointers (size 0) */
TEST(AuHConvertAqf32InvalidInput, NullPointersWithZeroSize) {
  qhmath_hvx_auh_convert_aqf32(nullptr, nullptr, 0);
  SUCCEED();
}

/* Null pointers (non-zero size): use death test when available */
TEST(AuHConvertAqf32InvalidInput, NullPointersWithNonZeroSize) {
#if defined(GTEST_HAS_DEATH_TEST) && GTEST_HAS_DEATH_TEST
  EXPECT_DEATH({ qhmath_hvx_auh_convert_aqf32(nullptr, nullptr, 10); }, ".*");
#else
  qhmath_hvx_auh_convert_aqf32(nullptr, nullptr, 10);
  SUCCEED();
#endif
}

/* Explicit main() to mirror legacy .c tests */
int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#else
TEST(UnsupportedArch, NotSupported) {
  SUCCEED() << "Hexagon architecture not supported; test skipped.";
}
int main() { return 0; }
#endif
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
