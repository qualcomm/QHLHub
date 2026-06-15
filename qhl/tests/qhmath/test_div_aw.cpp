#if RUN_ON_HVX == 1


/**
 * GoogleTest Migration Notes for test_div_aw.c:
 * ------------------------------------------------
 * Original logic tested qhmath_hvx_div_aw with:
 * - Positive cases (valid random arrays)
 * - Typical flow (vector lengths from 1 .. ARR_LEN)
 * - Boundary checks (tolerance of 256 on integer result)
 *
 * Replacements:
 * - INIT_INPUT_INT32 -> FillRandomInput() helper using std::mt19937
 * - generate_ref_output -> GenerateReference() helper
 * - Single TEST_F iterates all sizes
 * - printf -> EXPECT_* with compact messages
 */


#include <gtest/gtest.h>
#include <cstdint>
#include <cstring>
#include <random>
#include <algorithm>
#include <cmath>
#include <vector>

#include "qhmath_hvx.h"
#include "qhblas_test.h"
#include "qhmath.h"

namespace {

// Unique local type (avoid conflict with global range_int32_t)
struct LocalRange32 {
    int32_t low;
    int32_t high;
};

// Use macro-defined ARR_LEN from your environment and make a local constant
static constexpr uint32_t kArrLen = ARR_LEN;

// Q-format scales and tolerance (same as original test intent)
static constexpr float SCALE_Q31   = 2147483648.0f;  // 2^31
static constexpr float SCALE_Q16   = 65536.0f;       // 2^16
static constexpr float QFORMAT_IN  = SCALE_Q31;
static constexpr float QFORMAT_OUT = SCALE_Q16;
static constexpr int32_t TOLERANCE = 256;

// Ranges used for random generation (mirrors original intent)
static constexpr LocalRange32 ranges0[] = {
    { -999200000, -499600000 },
    { -499600000, -249800000 },
    { -249800000,          0 },
    {          0,  249800000 },
    {  249800000,  499600000 },
    {  499600000,  999200000 }
};
static constexpr size_t kRangeCnt0 = sizeof(ranges0) / sizeof(ranges0[0]);

class DivAwTest : public ::testing::Test {
protected:
    std::vector<int32_t> input_arr1;
    std::vector<int32_t> input_arr2;
    std::vector<int32_t> output;
    std::vector<int32_t> ref_output;

    void SetUp() override {
        input_arr1.resize(kArrLen);
        input_arr2.resize(kArrLen);
        output.resize(kArrLen);
        ref_output.resize(kArrLen);

        FillRandomInput(input_arr1);
        FillRandomInput(input_arr2);
        GenerateReference(kArrLen);
    }

    // Fill a vector with random values taken from the defined ranges
    void FillRandomInput(std::vector<int32_t>& vec) {
        std::mt19937 rng(static_cast<unsigned>(::testing::UnitTest::GetInstance()->random_seed()));
        std::uniform_int_distribution<int> range_selector(0, static_cast<int>(kRangeCnt0 - 1));
        for (uint32_t i = 0; i < kArrLen; ++i) {
            const LocalRange32& r = ranges0[range_selector(rng)];
            std::uniform_int_distribution<int32_t> value_dist(r.low, r.high);
            vec[i] = value_dist(rng);
        }
    }

    // Produce reference output using the same formula as the legacy test
    void GenerateReference(uint32_t size) {
        for (uint32_t i = 0; i < size; ++i) {
            float numerator   = static_cast<float>(input_arr1[i]) / QFORMAT_IN;
            float denominator = static_cast<float>(input_arr2[i]) / QFORMAT_IN;
            float q = numerator / denominator;
            ref_output[i] = static_cast<int32_t>(q * QFORMAT_OUT);
        }
    }

    // Compute absolute error between two int32_t values
    static int32_t AbsError(int32_t a, int32_t b) {
        int32_t diff = a - b;
        return diff < 0 ? -diff : diff;
    }
};

// Positive / typical flow test (covers random data, all vector sizes)
TEST_F(DivAwTest, RandomData_AllSizes) {
    for (uint32_t size = 1; size <= kArrLen; ++size) {
        // Zero-initialize the output buffer as the original test does
        std::fill(output.begin(), output.end(), 0);

        // Call the function under test
        qhmath_hvx_div_aw(input_arr1.data(),
                          input_arr2.data(),
                          output.data(),
                          size);

        // Verify each element up to 'size' against the reference
        for (uint32_t idx = 0; idx < size; ++idx) {
            int32_t err = AbsError(ref_output[idx], output[idx]);
            EXPECT_LE(err, TOLERANCE)
                << "Mismatch at index " << idx << " (size " << size << ")\n"
                << " input1 = " << input_arr1[idx]
                << " input2 = " << input_arr2[idx] << "\n"
                << " ref = " << ref_output[idx]
                << " out = " << output[idx];
        }
    }
}

// Zero-size should be a no-op (valid buffers, sentinel preserved)
TEST(DivAwInvalid, ZeroSizeNoOp) {
    std::vector<int32_t> a(kArrLen, 1);
    std::vector<int32_t> b(kArrLen, 1);
    std::vector<int32_t> out(kArrLen, 123);

    qhmath_hvx_div_aw(a.data(), b.data(), out.data(), 0);

    for (size_t i = 0; i < out.size(); ++i) {
        EXPECT_EQ(out[i], 123);
    }
}

} // namespace

// Keep main() outside any namespace
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#else

int main() { return 0; }

#endif // RUN_ON_HVX == 1
