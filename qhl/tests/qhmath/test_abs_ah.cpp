#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_abs_ah.c:
 * ------------------------------------------------
 * Original logic tested qhmath_abs_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges, varying sizes)
 *   - Boundary checks (no overwrite of memory outside the processed range)
 *
 * Original macros/logic and replacements:
 *   - Random input generation -> fillRandomInput() helper
 *   - Reference implementation (ok_abs_ah) -> okAbsAh() static function
 *   - Sentinel initialization (memset) -> explicit fill with sentinel values
 *   - Loop over sizes -> parameterized test (SizeParamTest)
 */


/**
 * GoogleTest migration of test_abs_ah.c
 * Validates qhmath_abs_ah for invalid inputs and varying sizes; checks no overwrite beyond 'n'.
 */
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "qhmath.h"

#ifndef TEST_DATA_CNT
#define TEST_DATA_CNT 1024
#endif

static const int16_t RANGE_LO = -32765;
static const int16_t RANGE_HI =  32765;
static const int16_t IN_SENTINEL  = static_cast<int16_t>(0xBABA);
static const int16_t OUT_SENTINEL = static_cast<int16_t>(0xE1E1);

/* Helper: generate random input data */
static void fillRandomInput(int16_a8_t* arr, uint32_t len) {
  for (uint32_t i = 0; i < len; ++i) {
    arr[i] = static_cast<int16_t>(RANGE_LO + (rand() % (RANGE_HI - RANGE_LO + 1)));
  }
}

/* Reference implementation (identical to ok_abs_ah in the legacy test) */
static int32_t okAbsAh(const int16_a8_t* input,
                       int16_a8_t* output,
                       uint32_t size) {
  if (!input || !output) return -1;
  if (size == 0) return -1;
  for (uint32_t i = 0; i < size; ++i) {
    int16_t v = input[i];
    if (v < 0) v = -v;
    output[i] = v;
  }
  return 0;
}

/* Fixture that holds common buffers */
class AbsAhTest : public ::testing::Test {
protected:
  int16_a8_t in_data [TEST_DATA_CNT];
  int16_a8_t ref_data[TEST_DATA_CNT];
  int16_a8_t in_tmp  [TEST_DATA_CNT];
  int16_a8_t out_data[TEST_DATA_CNT];

  void SetUp() override {
    /* generate a deterministic random seed for reproducibility */
    srand(0);
    fillRandomInput(in_data, TEST_DATA_CNT);
    ASSERT_EQ(okAbsAh(in_data, ref_data, TEST_DATA_CNT), 0);
  }

  /* Fill the working buffers with sentinel values and copy the first N elements of input. */
  void prepareBuffers(uint32_t n) {
    // Use typed fill to avoid byte-pattern issues; no sizeof(int16_a8_t).
    std::fill(std::begin(in_tmp),  std::end(in_tmp),  static_cast<int16_a8_t>(IN_SENTINEL));
    std::fill(std::begin(out_data), std::end(out_data), static_cast<int16_a8_t>(OUT_SENTINEL));

    // Copy exactly n elements; use element sizeof to avoid aligned-attribute warning.
    std::memcpy(in_tmp, in_data, n * sizeof(in_tmp[0]));
  }

  /* Verify that the first n elements match the reference and that the remaining keep sentinel values. */
  void verifyResult(uint32_t n) {
    for (uint32_t i = 0; i < TEST_DATA_CNT; ++i) {
      if (i < n) {
        EXPECT_EQ(out_data[i], ref_data[i])
            << "Mismatch at index " << i << " for size " << n;
      } else {
        EXPECT_EQ(in_tmp[i],  static_cast<int16_a8_t>(IN_SENTINEL))
            << "Input buffer overwritten beyond size " << n;
        EXPECT_EQ(out_data[i], static_cast<int16_a8_t>(OUT_SENTINEL))
            << "Output buffer written beyond size " << n;
      }
    }
  }
};

/* Invalid-input tests */
TEST_F(AbsAhTest, InvalidInputs) {
  EXPECT_EQ(qhmath_abs_ah(nullptr, out_data, TEST_DATA_CNT), -1);
  EXPECT_EQ(qhmath_abs_ah(in_data, nullptr, TEST_DATA_CNT), -1);
  EXPECT_EQ(qhmath_abs_ah(nullptr, nullptr, TEST_DATA_CNT), -1);
  EXPECT_EQ(qhmath_abs_ah(in_data, out_data, 0), -1);
}

/* Parameterized test over a selection of sizes */
class SizeParamTest : public AbsAhTest,
                      public ::testing::WithParamInterface<uint32_t> {};

TEST_P(SizeParamTest, VaryingSizes) {
  uint32_t n = GetParam();
  ASSERT_LE(n, TEST_DATA_CNT);
  prepareBuffers(n);
  int32_t ret = qhmath_abs_ah(in_tmp, out_data, n);
  EXPECT_EQ(ret, 0);
  verifyResult(n);
}

/* Test a few representative sizes: 1, 16, 128, full buffer */
INSTANTIATE_TEST_SUITE_P(
  Sizes,
  SizeParamTest,
  ::testing::Values(1u, 16u, 128u, TEST_DATA_CNT)
);

/* Full-range positive test (covers typical random data) */
TEST_F(AbsAhTest, FullRangeValid) {
  prepareBuffers(TEST_DATA_CNT);
  EXPECT_EQ(qhmath_abs_ah(in_tmp, out_data, TEST_DATA_CNT), 0);
  verifyResult(TEST_DATA_CNT);
}

/* Entry point for the test binary */
int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
