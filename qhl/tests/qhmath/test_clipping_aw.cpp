#if RUN_ON_HVX == 1


/**
 * GoogleTest Migration Notes for test_clipping_aw.c:
 * --------------------------------------------------
 * Original logic tested qhmath_hvx_clipping_aw with:
 * - Invalid inputs (NULL pointers, zero size) <-- covered with zero-size test
 * - Positive cases (valid arrays)             <-- full range of sizes
 * - Typical flow (random ranges/equivalence)  <-- input generated from ranges0
 * - Boundary checks (low_level / high_level limits)
 *
 * Original macros/logic and replacements:
 * - INIT_INPUT_INT32(...) -> generate_input() helper
 * - generate_ref_output() -> generate_ref_output() helper retained
 * - memset + loop over sizes -> single TEST_F covering 1..ARR_LEN
 * - Manual pass/fail -> EXPECT_* assertions
 */
#include <gtest/gtest.h>
#include <cstdint>
#include <cstring>
#include <random>
#include <algorithm>
#include "qhmath_hvx.h"

// ---------------------------------------------------------------------------
// Compatibility macro: allow tests to compile when exceptions are disabled
// (e.g., built with -fno-exceptions). GoogleTest's EXPECT_NO_THROW expands
// to a try/catch, which is rejected without exceptions. This macro falls
// back to a plain statement evaluation in that case.
// ---------------------------------------------------------------------------
#ifndef EXPECT_NO_THROW_SAFE
#  if defined(GTEST_HAS_EXCEPTIONS) && GTEST_HAS_EXCEPTIONS
#    define EXPECT_NO_THROW_SAFE(stmt) EXPECT_NO_THROW(stmt)
#  else
#    define EXPECT_NO_THROW_SAFE(stmt) do { (void)(stmt); } while (0)
#  endif
#endif

namespace {

constexpr std::size_t ARR_LEN = 256;

struct range_int32_t { int32_t low; int32_t high; };

static const range_int32_t ranges0[] = {
    { -200000,  -10000 },
    {  -10000,   -1000 },
    {   -1000,     1000 },
    {    1000,    10000 },
    {   10000,   200000 }
};
static const std::size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(*ranges0);

static int32_t low_level  = -1010;
static int32_t high_level =  1010;

static void generate_input(int32_t* arr, std::size_t len) {
    std::mt19937 rng(0xDEADBEEF); // deterministic
    std::uniform_int_distribution<int> which(0, static_cast<int>(RANGE_CNT0 - 1));
    for (std::size_t i = 0; i < len; ++i) {
        const range_int32_t& r = ranges0[which(rng)];
        std::uniform_int_distribution<int32_t> val(r.low, r.high);
        arr[i] = val(rng);
    }
}

static void generate_ref_output(const int32_t* input, int32_t* ref, std::size_t size) {
    for (std::size_t i = 0; i < size; ++i) {
        int32_t v = input[i];
        if (v < low_level)       v = low_level;
        else if (v > high_level) v = high_level;
        ref[i] = v;
    }
}

class ClippingAWTest : public ::testing::Test {
protected:
    int32_t input_arr[ARR_LEN];
    int32_t output[ARR_LEN];
    int32_t ref_output[ARR_LEN];

    void SetUp() override {
        generate_input(input_arr, ARR_LEN);
        generate_ref_output(input_arr, ref_output, ARR_LEN);
    }

    void ExpectEqualUpTo(std::size_t len) {
        for (std::size_t i = 0; i < len; ++i) {
            EXPECT_EQ(output[i], ref_output[i])
                << "Mismatch at index " << i
                << " (input=" << input_arr[i]
                << ", low=" << low_level
                << ", high=" << high_level << ")";
        }
    }
};

TEST_F(ClippingAWTest, ValidLengths) {
    for (std::size_t len = 1; len <= ARR_LEN; ++len) {
        std::memset(output, 0, sizeof(output));
        qhmath_hvx_clipping_aw(input_arr, output, static_cast<uint32_t>(len),
                               low_level, high_level);
        ExpectEqualUpTo(len);
    }
}

// Zero length: should not modify output
TEST_F(ClippingAWTest, ZeroLengthDoesNothing) {
    std::memset(output, 0xAA, sizeof(output));
    qhmath_hvx_clipping_aw(input_arr, output, 0, low_level, high_level);
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], static_cast<int32_t>(0xAAAAAAAA))
            << "Output modified at index " << i;
    }
}

// Boundary values: keep exact limits, clip outside
TEST_F(ClippingAWTest, BoundaryValuesPreservedAndClipped) {
    input_arr[0] = low_level - 1;  // below low
    input_arr[1] = low_level;      // exactly low
    input_arr[2] = high_level;     // exactly high
    input_arr[3] = high_level + 1; // above high

    ref_output[0] = low_level;
    ref_output[1] = low_level;
    ref_output[2] = high_level;
    ref_output[3] = high_level;

    std::memset(output, 0, sizeof(output));
    qhmath_hvx_clipping_aw(input_arr, output, 4, low_level, high_level);
    ExpectEqualUpTo(4);
}

// Null pointers (size-zero path) — macro-safe for no-exception builds
TEST(ClippingAW, NullPointersSizeZeroIsSafe) {
    EXPECT_NO_THROW_SAFE(qhmath_hvx_clipping_aw(nullptr, nullptr, 0, low_level, high_level));
}

} // namespace

// Explicit main so CDSP harness can invoke this test binary
int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#else

int main() { return 0; }

#endif // RUN_ON_HVX == 1
