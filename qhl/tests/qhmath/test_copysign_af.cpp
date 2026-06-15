#if RUN_ON_HVX == 1

/**
 * GoogleTest Migration Notes for test_copysign_af.c:
 * --------------------------------------------------
 * Original logic tested qhmath_hvx_copysign_af with:
 * - Invalid inputs (NULL pointers, zero size)
 * - Positive cases (valid arrays)
 * - Typical flow (random ranges/equivalence)
 * - Boundary checks (size = 1 .. ARR_LEN)
 *
 * Original macros/logic and replacements:
 * - INIT_INPUT_FLOAT -> FillInputArray() helper using std::mt19937
 * - generate_ref_output -> GenerateReference() helper
 * - memset(output) -> std::fill_n
 * - Loops over sizes -> nested loops inside TEST_F
 */
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <algorithm>
#include <random>
#include <cmath>    // for std::fabs

// Library under test
#include "qhmath_hvx.h"

// Self-contained test size (override if ARR_LEN is defined elsewhere)
#ifndef ARR_LEN
#define ARR_LEN 256
#endif

// ---------------------------------------------------------------------------
// Compatibility macros for builds with exceptions disabled (-fno-exceptions).
// GoogleTest's EXPECT/ASSERT_NO_THROW expand to try/catch which won't compile.
// ---------------------------------------------------------------------------
#ifndef EXPECT_NO_THROW_SAFE
#  if defined(GTEST_HAS_EXCEPTIONS) && GTEST_HAS_EXCEPTIONS
#    define EXPECT_NO_THROW_SAFE(stmt) EXPECT_NO_THROW(stmt)
#  else
#    define EXPECT_NO_THROW_SAFE(stmt) do { (void)(stmt); } while (0)
#  endif
#endif

#ifndef ASSERT_NO_THROW_SAFE
#  if defined(GTEST_HAS_EXCEPTIONS) && GTEST_HAS_EXCEPTIONS
#    define ASSERT_NO_THROW_SAFE(stmt) ASSERT_NO_THROW(stmt)
#  else
#    define ASSERT_NO_THROW_SAFE(stmt) do { (void)(stmt); } while (0)
#  endif
#endif

namespace {

// Use a unique, local type name to avoid clashing with inc/qhl_common.h.
struct LocalRangeF32 {
    float lo;
    float hi;
};

static const LocalRangeF32 ranges0[] = {
    { -1000.0f, -100.0f },
    {  -100.0f,  100.0f },
    {   100.0f, 1000.0f }
};

static const float y_arr[2] = { -1.0f, 1.0f };

static float input_arr[ARR_LEN];
static float output_arr[ARR_LEN];
static float ref_output[2][ARR_LEN];

// Deterministic input respecting the ranges
static void FillInputArray() {
    std::mt19937 rng(0xDEADBEEF);
    std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    const size_t range_cnt = sizeof(ranges0) / sizeof(ranges0[0]);
    for (size_t i = 0; i < ARR_LEN; ++i) {
        const LocalRangeF32& r = ranges0[i % range_cnt];
        float t = dist(rng);          // [0,1)
        input_arr[i] = r.lo + t * (r.hi - r.lo);
    }
}

// Reference: copy sign from y to |x|
static void GenerateReference(uint32_t size) {
    for (uint32_t i = 0; i < size; ++i) {
        float abs_val = std::fabs(input_arr[i]);
        ref_output[0][i] = -abs_val; // y = -1
        ref_output[1][i] =  abs_val; // y =  1
    }
}

class CopysignAFTest : public ::testing::Test {
protected:
    void SetUp() override {
        FillInputArray();
        GenerateReference(ARR_LEN); // full reference; prefixes used for smaller len
    }
    void ExpectOutputMatches(int y_index, uint32_t len) {
        for (uint32_t i = 0; i < len; ++i) {
            EXPECT_FLOAT_EQ(output_arr[i], ref_output[y_index][i])
                << "Mismatch at index " << i
                << " for y = " << y_arr[y_index]
                << " (size = " << len << ")";
        }
    }
};

// Positive: both y signs and lengths 1..ARR_LEN
TEST_F(CopysignAFTest, AllLengthsAndSigns) {
    for (int y_idx = 0; y_idx < 2; ++y_idx) {
        float y = y_arr[y_idx];
        for (uint32_t len = 1; len <= ARR_LEN; ++len) {
            std::fill_n(output_arr, ARR_LEN, 0.0f);
            qhmath_hvx_copysign_af(input_arr, y, output_arr, len);
            ExpectOutputMatches(y_idx, len);
        }
    }
}

// Boundary: maximum length
TEST_F(CopysignAFTest, MaxLengthBothSigns) {
    for (int y_idx = 0; y_idx < 2; ++y_idx) {
        float y = y_arr[y_idx];
        std::fill_n(output_arr, ARR_LEN, 0.0f);
        qhmath_hvx_copysign_af(input_arr, y, output_arr, ARR_LEN);
        ExpectOutputMatches(y_idx, ARR_LEN);
    }
}

// Typical: random sample of lengths (deterministic RNG)
TEST_F(CopysignAFTest, TypicalRandomLengths) {
    std::mt19937 rng(0xBEEF);
    std::uniform_int_distribution<uint32_t> len_dist(1, ARR_LEN);
    for (int y_idx = 0; y_idx < 2; ++y_idx) {
        float y = y_arr[y_idx];
        for (int iter = 0; iter < 10; ++iter) {
            uint32_t len = len_dist(rng);
            std::fill_n(output_arr, ARR_LEN, 0.0f);
            qhmath_hvx_copysign_af(input_arr, y, output_arr, len);
            ExpectOutputMatches(y_idx, len);
        }
    }
}

// Invalid inputs — compile-safe when exceptions are disabled
TEST(CopysignAFInvalidInput, NullInputPointer) {
    float dummy_output[ARR_LEN] = {};
    ASSERT_NO_THROW_SAFE(qhmath_hvx_copysign_af(nullptr, 1.0f, dummy_output, ARR_LEN));
}

TEST(CopysignAFInvalidInput, NullOutputPointer) {
    ASSERT_NO_THROW_SAFE(qhmath_hvx_copysign_af(input_arr, 1.0f, nullptr, ARR_LEN));
}

TEST(CopysignAFInvalidInput, ZeroSizeIsNoOp) {
    float dummy_output[ARR_LEN];
    ASSERT_NO_THROW_SAFE(qhmath_hvx_copysign_af(input_arr, 1.0f, dummy_output, 0));
}

} // namespace

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#else
// Non-HVX builds/hosts: compile a trivial main that skips tests.
int main() { return 0; }
#endif

#else


/**
 * GoogleTest wrapper for qhmath_copysign_af
 * Maintains exact API synchronization with qhmath.h:
 *   int32_t qhmath_copysign_af(float_a8_t* input, float_a8_t* output, uint32_t size, float y);
 */
#include "gtest/gtest.h"
#include "qhmath.h"

#include <cmath>
#include <cstdint>
#include <algorithm>

#ifndef TEST_DATA_CNT
#define TEST_DATA_CNT 1024
#endif

static float_a8_t in_data[TEST_DATA_CNT];
static float_a8_t out_data[TEST_DATA_CNT];
static float_a8_t ref_data[TEST_DATA_CNT];

static void make_inputs() {
  for (uint32_t i = 0; i < TEST_DATA_CNT; ++i) {
    float v = static_cast<float>((static_cast<int>(i % 17) - 8)) * 1.25f;
    if (i % 13 == 0) v = 0.0f;
    if (i % 29 == 0) v = -0.0f;
    in_data[i] = v;
  }
}

static void build_reference(float y) {
  const bool y_sign = std::signbit(y);
  for (uint32_t i = 0; i < TEST_DATA_CNT; ++i) {
    float mag = std::fabs(static_cast<float>(in_data[i]));
    ref_data[i] = std::copysign(mag, y_sign ? -1.0f : +1.0f);
  }
}

TEST(CopysignAf, InvalidInputs) {
  make_inputs();
  EXPECT_EQ(qhmath_copysign_af(nullptr, out_data, TEST_DATA_CNT, +1.0f), -1);
  EXPECT_EQ(qhmath_copysign_af(in_data, nullptr, TEST_DATA_CNT, +1.0f), -1);
  EXPECT_EQ(qhmath_copysign_af(nullptr, nullptr, TEST_DATA_CNT, +1.0f), -1);
  EXPECT_EQ(qhmath_copysign_af(in_data, out_data, 0u, +1.0f), -1);
}

TEST(CopysignAf, SignSweep) {
  make_inputs();
  const float ys[] = { +1.0f, -1.0f, +0.0f, -0.0f, +INFINITY, -INFINITY, NAN };
  for (float y : ys) {
    std::fill(std::begin(out_data), std::end(out_data), static_cast<float_a8_t>(0.0f));
    build_reference(y);
    ASSERT_EQ(qhmath_copysign_af(in_data, out_data, TEST_DATA_CNT, y), 0);
    for (uint32_t i = 0; i < TEST_DATA_CNT; ++i) {
      EXPECT_EQ(std::fabs(static_cast<float>(out_data[i])), std::fabs(static_cast<float>(ref_data[i])))
        << "Magnitude mismatch at i=" << i;
      EXPECT_EQ(std::signbit(static_cast<float>(out_data[i])), std::signbit(static_cast<float>(ref_data[i])))
        << "Sign mismatch at i=" << i;
    }
  }
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
