#if RUN_ON_HVX == 1

/**
 * GoogleTest Migration Notes for test_auh_convert_aqf16.c
 */
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>

#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
#include <math.h>

static constexpr int SIZE = 65536 + 100;
using IN_TYPE  = uint16_t;
using OUT_TYPE = uint16_t;

static void FillInputPattern(IN_TYPE* buf, int size) {
  int k = 0;
  for (int i = 0; i < size; ++i) {
    buf[i] = static_cast<IN_TYPE>(k);
    ++k;
    if (k == 1024) k = 0;
  }
}

class AqhConvertAqf16Test : public ::testing::Test {
protected:
  IN_TYPE*  arg_;
  qf16_t*   qf_ref_;
  OUT_TYPE* int_ref_;
  OUT_TYPE* int_test_;

  void SetUp() override {
    ASSERT_EQ(0, posix_memalign(reinterpret_cast<void**>(&arg_),     128, sizeof(IN_TYPE) * SIZE));
    ASSERT_EQ(0, posix_memalign(reinterpret_cast<void**>(&qf_ref_),  128, sizeof(qf16_t)  * SIZE));
    ASSERT_EQ(0, posix_memalign(reinterpret_cast<void**>(&int_ref_), 128, sizeof(OUT_TYPE) * SIZE));
    ASSERT_EQ(0, posix_memalign(reinterpret_cast<void**>(&int_test_),128, sizeof(OUT_TYPE) * SIZE));

    FillInputPattern(arg_, SIZE);
    std::memset(qf_ref_,  0, sizeof(qf16_t)  * SIZE);
    std::memset(int_ref_, 0, sizeof(OUT_TYPE) * SIZE);
    std::memset(int_test_,0, sizeof(OUT_TYPE) * SIZE);
  }

  void TearDown() override {
    free(arg_);
    free(qf_ref_);
    free(int_ref_);
    free(int_test_);
  }
};

/* Positive / typical flow */
TEST_F(AqhConvertAqf16Test, MatchesReferenceImplementation) {
  qhmath_hvx_aqf16_convert_auh_ref(arg_, qf_ref_, SIZE);
  qhmath_hvx_auh_convert_aqf16_ref(qf_ref_, int_ref_, SIZE);
  qhmath_hvx_auh_convert_aqf16(qf_ref_, int_test_, SIZE);

  // cmp_uh returns 0 on match
  int cmp_result = qhmath_hvx_cmp_uh(int_ref_, int_test_, SIZE, 1);
  EXPECT_EQ(0, cmp_result) << "Conversion qf16 -> uint16 mismatches with reference implementation";
}

/* Invalid-input: zero size comparison is defined to match */
TEST_F(AqhConvertAqf16Test, HandlesZeroSize) {
  int cmp_zero = qhmath_hvx_cmp_uh(int_ref_, int_test_, 0, 1);
  EXPECT_EQ(0, cmp_zero);
}

/* Boundary elements */
TEST_F(AqhConvertAqf16Test, BoundaryElementsAreCorrect) {
  qhmath_hvx_aqf16_convert_auh_ref(arg_, qf_ref_, SIZE);
  qhmath_hvx_auh_convert_aqf16_ref(qf_ref_, int_ref_, SIZE);
  qhmath_hvx_auh_convert_aqf16(qf_ref_, int_test_, SIZE);

  for (int idx = SIZE - 5; idx < SIZE; ++idx) {
    EXPECT_EQ(int_ref_[idx], int_test_[idx]) << "Mismatch at boundary index " << idx;
  }
}

/* Explicit main() to mirror legacy .c tests */
int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#else
int main() { return 0; }
#endif
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
