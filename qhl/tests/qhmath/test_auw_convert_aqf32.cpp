#if RUN_ON_HVX == 1

/**
 * GoogleTest migration for test_auw_convert_aqf32.c
 * Behavior mirrored:
 *  - Random uint32 input
 *  - uint32 -> qf32 (reference), then qf32 -> uint32 (reference + intrinsic)
 *  - Compare with qhmath_hvx_cmp_uw(...): returns 0 on match
 *  - Edge cases: size=0, size=1; invalid inputs with death tests
 */
#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68) && (__HEXAGON_ARCH__ < 79)

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <random>

extern "C" {
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
#include <math.h>
}

static const size_t TEST_SIZE = 65536 + 100;
static const size_t ALIGNMENT = 128;

/* Deterministic random pattern similar to legacy */
static void FillRandom(uint32_t* buf, size_t count) {
  std::mt19937 rng(0xDEADBEEF);
  std::uniform_int_distribution<uint32_t> dist(0, 0xFFFF);
  for (size_t i = 0; i < count; ++i) {
    buf[i] = (static_cast<uint32_t>(i) << 6) ^ (dist(rng) & 0xFFFF);
  }
}

class ConvertAqf32Test : public ::testing::Test {
protected:
  qf32_t*   qf_ref_;
  uint32_t* int_ref_;
  uint32_t* int_test_;
  uint32_t* arg_;

  void SetUp() override {
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&arg_),     ALIGNMENT, sizeof(uint32_t) * TEST_SIZE), 0);
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&qf_ref_),  ALIGNMENT, sizeof(qf32_t)   * TEST_SIZE), 0);
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&int_ref_), ALIGNMENT, sizeof(uint32_t) * TEST_SIZE), 0);
    ASSERT_EQ(posix_memalign(reinterpret_cast<void**>(&int_test_),ALIGNMENT, sizeof(uint32_t) * TEST_SIZE), 0);
    FillRandom(arg_, TEST_SIZE);
  }
  void TearDown() override {
    free(arg_);
    free(qf_ref_);
    free(int_ref_);
    free(int_test_);
  }
};

/* Positive / typical flow */
TEST_F(ConvertAqf32Test, ValidConversionMatchesReference) {
  qhmath_hvx_aqf32_convert_auw_ref(arg_, qf_ref_, TEST_SIZE);
  qhmath_hvx_auw_convert_aqf32_ref(qf_ref_, int_ref_, TEST_SIZE);
  qhmath_hvx_auw_convert_aqf32(qf_ref_, int_test_, TEST_SIZE);

  int cmp = qhmath_hvx_cmp_uw(int_ref_, int_test_, TEST_SIZE, 1);
  EXPECT_EQ(cmp, 0) << "Intrinsic conversion differs from reference implementation.";
}

/* Zero-size no-op */
TEST_F(ConvertAqf32Test, ZeroSizeDoesNotCrash) {
  qhmath_hvx_aqf32_convert_auw_ref(arg_, qf_ref_, 0);
  qhmath_hvx_auw_convert_aqf32_ref(qf_ref_, int_ref_, 0);
  qhmath_hvx_auw_convert_aqf32(qf_ref_, int_test_, 0);
  SUCCEED();
}

/* Single element (use a small deterministic value) */
TEST_F(ConvertAqf32Test, SingleElementConversion) {
  const size_t sz = 1;

  // Safe small value to avoid precision/normalization corner cases
  arg_[0] = 0u;

  qhmath_hvx_aqf32_convert_auw_ref(arg_, qf_ref_, sz);
  qhmath_hvx_auw_convert_aqf32_ref(qf_ref_, int_ref_, sz);
  qhmath_hvx_auw_convert_aqf32(qf_ref_, int_test_, sz);

  int cmp = qhmath_hvx_cmp_uw(int_ref_, int_test_, sz, 1);
  EXPECT_EQ(cmp, 0) << "Single-element conversion mismatch (cmp_uw != 0)";
}

/* Invalid inputs – null pointers for non-zero size: expect death if supported */
TEST(InvalidInput, NullPointers) {
#if defined(GTEST_HAS_DEATH_TEST) && GTEST_HAS_DEATH_TEST
  EXPECT_DEATH_IF_SUPPORTED(qhmath_hvx_auw_convert_aqf32(nullptr, nullptr, TEST_SIZE), ".*");
  EXPECT_DEATH_IF_SUPPORTED(qhmath_hvx_auw_convert_aqf32_ref(nullptr, nullptr, TEST_SIZE), ".*");
  EXPECT_DEATH_IF_SUPPORTED(qhmath_hvx_aqf32_convert_auw_ref(nullptr, nullptr, TEST_SIZE), ".*");
#else
  SUCCEED();
#endif
}

/* Comparator sanity – match detected (cmp == 0) */
TEST(ComparisonHelper, MatchDetected) {
  const size_t sz = 10;
  uint32_t a[sz];
  uint32_t b[sz];
  for (size_t i = 0; i < sz; ++i) {
    a[i] = static_cast<uint32_t>(i);
    b[i] = a[i];  // identical
  }
  int cmp = qhmath_hvx_cmp_uw(a, b, sz, 1);
  EXPECT_EQ(cmp, 0) << "Comparator failed to recognize matching buffers.";
}

/* Explicit main() (uniform with other tests) */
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
