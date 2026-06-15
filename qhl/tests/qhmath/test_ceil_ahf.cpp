#if RUN_ON_HVX == 1


/**
 * GoogleTest Migration Notes for test_ceil_ahf.c:
 * ------------------------------------------------
 * Original logic tested qhmath_hvx_ceil_ahf with:
 * - Invalid inputs (NULL pointers, zero size)
 * - Positive cases (valid arrays)
 * - Typical flow (random ranges/equivalence)
 * - Boundary checks
 *
 * Original macros/logic and replacements:
 * - INIT_INPUT_FLOAT16 -> generateInput() helper (random values in defined ranges)
 * - TEST_INVALID_INPUT_A1 -> explicit loop over test_invalid structs with EXPECT_EQ
 * - TEST_INPUT_QFLOAT_A1 -> generate reference output, call kernel, compare with EXPECT_NEAR
 * - range_float_t, ARR_LEN, etc. are defined locally for the test.
 */
 
#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68)
 
#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <random>
#include <algorithm>

// Include the header that declares qhmath_hvx_ceil_ahf.
// Adjust the path if your project uses a different include location.
#include "qhmath_hvx.h"

namespace {

constexpr uint32_t ARR_LEN = 256; // mirrors original macro

struct range_float_t {
    float low;
    float high;
};

static const range_float_t ranges0[] = {
    {-100.0f, -10.0f},
    {-10.0f,  -0.001f},
    {-0.001f,  0.001f},
    { 0.001f, 10.0f},
    {10.0f,   100.0f}
};
static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

// Helper: fill `arr` with `size` random __fp16 values from the ranges above.
// Deterministic RNG for reproducibility across runs.
void generateInput(__fp16* arr, uint32_t size) {
    std::mt19937 rng(12345);
    std::uniform_int_distribution<size_t> rangeDist(0, RANGE_CNT0 - 1);
    for (uint32_t i = 0; i < size; ++i) {
        const range_float_t& r = ranges0[rangeDist(rng)];
        std::uniform_real_distribution<float> valDist(r.low, r.high);
        arr[i] = static_cast<__fp16>(valDist(rng));
    }
}

// Reference output: ceilf element-wise.
void generateRefOutput(const __fp16* input, __fp16* ref, uint32_t size) {
    for (uint32_t i = 0; i < size; ++i) {
        ref[i] = static_cast<__fp16>(std::ceilf(static_cast<float>(input[i])));
    }
}

// Invalid-input test case container
struct TestInvalid {
    __fp16* input_arr;
    __fp16* output;
    uint32_t length;
    int32_t expect_res;
};

static __fp16 input_arr[ARR_LEN];
static __fp16 output_arr[ARR_LEN];

static const TestInvalid invalid_cases[] = {
    {input_arr, output_arr, 0,      -1},
    {input_arr, nullptr,    ARR_LEN, -1},
    {input_arr, nullptr,    0,      -1},
    {nullptr,   output_arr, ARR_LEN, -1},
    {nullptr,   output_arr, 0,      -1},
    {nullptr,   nullptr,    ARR_LEN, -1},
    {nullptr,   nullptr,    0,      -1},
    {input_arr, output_arr, ARR_LEN, 0} // valid case (used below)
};

// ----- Test fixture -----
class CeilAhfTest : public ::testing::Test {
protected:
    void SetUp() override {
        generateInput(input_arr, ARR_LEN);
    }
    static constexpr float kTolerance = 1e-3f; // adequate for half-precision comparisons
};

TEST_F(CeilAhfTest, InvalidInputs) {
    for (const auto& tc : invalid_cases) {
        // Skip the known valid entry; it's checked in the next test.
        if (tc.expect_res == 0 && tc.input_arr == input_arr && tc.output == output_arr && tc.length == ARR_LEN)
            continue;

        int32_t ret = qhmath_hvx_ceil_ahf(tc.input_arr, tc.output, tc.length);
        EXPECT_EQ(ret, tc.expect_res)
            << "Failed for case: input=" << static_cast<const void*>(tc.input_arr)
            << " output=" << static_cast<const void*>(tc.output)
            << " length=" << tc.length;
    }
}

TEST_F(CeilAhfTest, ValidInputMatchesReference) {
    __fp16 ref_output[ARR_LEN];
    generateRefOutput(input_arr, ref_output, ARR_LEN);

    int32_t ret = qhmath_hvx_ceil_ahf(input_arr, output_arr, ARR_LEN);
    EXPECT_EQ(ret, 0) << "Kernel should return 0 for valid inputs";

    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(static_cast<float>(output_arr[i]),
                    static_cast<float>(ref_output[i]),
                    kTolerance)
            << "Mismatch at index " << i;
    }
}

} // namespace

// Explicit main so CDSP harness can invoke this test binary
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
