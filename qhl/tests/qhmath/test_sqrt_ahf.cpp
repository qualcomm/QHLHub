#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_sqrt_ahf.cpp
 * @brief
 *   GoogleTest wrapper for qhmath_hvx_sqrt_ahf accuracy & invalid-input tests.
 *
 * @details
 *   - Input ranges: { [0,10], [10,100] } (matches original .c).
 *   - Vector-length sweep 1..ARR_LEN; absolute tolerance = 0.2f.
 *   - Invalid-input matrix mirrored from original test_data.
 *   - ABI-safe handling of __fp16 (no by-value params).
 *   - DSP architecture guard and main() preserved.
 *=============================================================================
 */
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <algorithm>

extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
#include "qhl_common.h" // defines range_float_t { float lo; float hi; }
}

#ifndef ARR_LEN
static constexpr uint32_t ARR_LEN = 256;
#endif

namespace {
static constexpr float kTolerance = 0.2f;

// Use range_float_t from qhl_common.h
static range_float_t ranges0[] = {
    {0.0f, 10.0f},
    {10.0f, 100.0f}
};

struct test_invalid {
    __fp16* input_arr;
    __fp16* output;
    uint32_t length;
    int32_t expect_res;
};

static __fp16 input_arr[ARR_LEN];
static __fp16 ref_output[ARR_LEN];
static __fp16 output[ARR_LEN];

static test_invalid test_data[] = {
    {input_arr, output, 0, -1},
    {input_arr, nullptr, ARR_LEN, -1},
    {input_arr, nullptr, 0, -1},
    {nullptr, output, ARR_LEN, -1},
    {nullptr, output, 0, -1},
    {nullptr, nullptr, ARR_LEN, -1},
    {nullptr, nullptr, 0, -1},
    {input_arr, output, ARR_LEN, 0} // valid case
};

// ABI-safe helper for error computation
static float AbsError(const __fp16* a, const __fp16* b) {
    return std::fabs(static_cast<float>(*a) - static_cast<float>(*b));
}
} // namespace

class SqrtAhfTest : public ::testing::Test {
protected:
    void GenerateInput() {
        std::mt19937 rng(12345);
        std::uniform_int_distribution<size_t> pick(0, sizeof(ranges0)/sizeof(ranges0[0]) - 1);
        for (uint32_t i = 0; i < ARR_LEN; ++i) {
            const auto& r = ranges0[pick(rng)];
            std::uniform_real_distribution<float> dist(r.lo, r.hi);
            input_arr[i] = static_cast<__fp16>(dist(rng));
        }
    }

    void GenerateReference() {
        for (uint32_t i = 0; i < ARR_LEN; ++i) {
            ref_output[i] = static_cast<__fp16>(std::sqrt(static_cast<float>(input_arr[i])));
        }
    }

    void SetUp() override {
        GenerateInput();
        GenerateReference();
    }
};

TEST_F(SqrtAhfTest, InvalidInputs) {
    for (size_t idx = 0; idx < sizeof(test_data)/sizeof(test_data[0]); ++idx) {
        const auto& ti = test_data[idx];
        if (ti.expect_res == 0) continue; // skip valid case
        int ret = qhmath_hvx_sqrt_ahf(ti.input_arr, ti.output, ti.length);
        EXPECT_EQ(ret, ti.expect_res)
            << "Failed for length=" << ti.length;
    }
}

TEST_F(SqrtAhfTest, ValidInputReturnsZero) {
    const auto& ti = test_data[sizeof(test_data)/sizeof(test_data[0]) - 1];
    EXPECT_EQ(qhmath_hvx_sqrt_ahf(ti.input_arr, ti.output, ti.length), 0);
}

TEST_F(SqrtAhfTest, AccuracyAcrossLengths) {
    for (uint32_t len = 1; len <= ARR_LEN; ++len) {
        std::memset(output, 0, sizeof(output));
        ASSERT_EQ(qhmath_hvx_sqrt_ahf(input_arr, output, len), 0);
        for (uint32_t i = 0; i < len; ++i) {
            float err = AbsError(&ref_output[i], &output[i]);
            EXPECT_LE(err, kTolerance)
                << "idx=" << i << " len=" << len
                << " in=" << static_cast<float>(input_arr[i])
                << " ref=" << static_cast<float>(ref_output[i])
                << " got=" << static_cast<float>(output[i])
                << " err=" << err;
        }
    }
}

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
