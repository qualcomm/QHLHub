#if RUN_ON_HVX == 1


/**
 * GoogleTest Migration Notes for test_copysign_ahf.c:
 * --------------------------------------------------
 * Original logic tested qhmath_hvx_copysign_ahf with:
 * - Invalid inputs (NULL pointers, zero size) <-- added as separate test
 * - Positive cases (valid arrays)             <-- covered in ValidCases test
 * - Typical flow (random ranges/equivalence)  <-- input generation mimics INIT_INPUT_FLOAT16
 * - Boundary checks (size = 1 .. ARR_LEN)     <-- loop over all lengths
 *
 * Replacements:
 * - INIT_INPUT_FLOAT16(...) -> GenerateInput()
 * - generate_ref_output     -> GenerateReference()
 * - memset(output,0,…)      -> std::fill
 * - Loops over sizes/y      -> nested loops in TEST
 */
#if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79
#include <gtest/gtest.h>
#include <cstdint>
#include <cstring>
#include <array>
#include <random>
#include <algorithm>
#include "qhmath_hvx.h"

// ---------------------------------------------------------------------------
// Safe no-throw macros for -fno-exceptions builds. GoogleTest's EXPECT/ASSERT_NO_THROW
// expand to try/catch, which won't compile when exceptions are disabled.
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

constexpr std::size_t ARR_LEN = 128;

// Keep helper types local to avoid global typedef conflicts.
struct local_range_float_t {
    float lo;
    float hi;
};

static const local_range_float_t ranges0[] = {
    { -1000.0f, -100.0f },
    {  -100.0f,  100.0f },
    {   100.0f, 1000.0f }
};
static const std::size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

static const std::array<__fp16, 2> y_arr = {
    static_cast<__fp16>(-1.0f),
    static_cast<__fp16>( 1.0f)
};

class CopysignTest : public ::testing::Test {
protected:
    std::array<__fp16, ARR_LEN> input_arr_;
    std::array<__fp16, ARR_LEN> output_;
    std::array<std::array<__fp16, ARR_LEN>, y_arr.size()> ref_output_;

    void SetUp() override {
        GenerateInput();
    }

    void GenerateInput() {
        std::mt19937 rng{12345}; // deterministic
        std::uniform_int_distribution<std::size_t> range_dist(0, RANGE_CNT0 - 1);
        for (std::size_t i = 0; i < ARR_LEN; ++i) {
            const auto& r = ranges0[range_dist(rng)];
            std::uniform_real_distribution<float> val_dist(r.lo, r.hi);
            float v = val_dist(rng);
            input_arr_[i] = static_cast<__fp16>(v);
        }
    }

    void GenerateReference(std::size_t y_idx) {
        const __fp16 y = y_arr[y_idx];
        for (std::size_t i = 0; i < ARR_LEN; ++i) {
            __fp16 abs_val    = input_arr_[i] < 0 ? -input_arr_[i] : input_arr_[i];
            __fp16 signed_val = (y < 0) ? -abs_val : abs_val;
            ref_output_[y_idx][i] = signed_val;
        }
    }
};

} // anonymous namespace

// Invalid input tests (size-zero path is safe and compile-friendly)
TEST(CopysignInvalidInput, NullPointersSizeZeroIsSafe) {
    __fp16 y = static_cast<__fp16>(1.0f);
    __fp16 output[1] = { static_cast<__fp16>(0) };
    // input nullptr, size=0
    EXPECT_NO_THROW_SAFE(qhmath_hvx_copysign_ahf(nullptr, &y, output, 0));
    // y nullptr, size=0
    __fp16 input[1] = { static_cast<__fp16>(0) };
    EXPECT_NO_THROW_SAFE(qhmath_hvx_copysign_ahf(input, nullptr, output, 0));
    // output nullptr, size=0
    EXPECT_NO_THROW_SAFE(qhmath_hvx_copysign_ahf(input, &y, nullptr, 0));
}

TEST(CopysignInvalidInput, ZeroSizeIsNoOp) {
    __fp16 input[ARR_LEN]  = { static_cast<__fp16>(0) };
    __fp16 output[ARR_LEN] = { static_cast<__fp16>(0) };
    __fp16 y = static_cast<__fp16>(-1.0f);
    ASSERT_NO_THROW_SAFE(qhmath_hvx_copysign_ahf(input, &y, output, 0));
}

// Valid cases: exhaustive size and y-value coverage
TEST_F(CopysignTest, ValidCases) {
    for (std::size_t y_idx = 0; y_idx < y_arr.size(); ++y_idx) {
        GenerateReference(y_idx);
        __fp16 y = y_arr[y_idx]; // non-const to match __fp16* parameter
        for (std::size_t len = 1; len <= ARR_LEN; ++len) {
            std::fill(output_.begin(), output_.end(), static_cast<__fp16>(0));
            qhmath_hvx_copysign_ahf(input_arr_.data(), &y, output_.data(),
                                    static_cast<uint32_t>(len));
            for (std::size_t i = 0; i < len; ++i) {
                EXPECT_EQ(output_[i], ref_output_[y_idx][i])
                    << "Mismatch at index " << i
                    << " (len=" << len << ", y=" << static_cast<float>(y) << ")";
            }
        }
    }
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
