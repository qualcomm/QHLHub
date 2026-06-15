#if RUN_ON_HVX == 1

/**
 * GoogleTest version of legacy test_atan_af.c
 * Exact behavior mirrored:
 *  - Input generated via INIT_INPUT_FLOAT(...) using ranges [-1000, 1000]
 *  - Reference: atan(input[i])
 *  - error_percent = (ref - out) / ref * 100.0f  (no fabs)
 *  - Fail if error_percent > 5
 *  - Print PASS/FAIL counts like the original
 */
#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68)

#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <stdlib.h>  // for ::aligned_alloc

extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
}

// Same ranges as legacy
static range_float_t ranges0[] = { { -1000.0f, 1000.0f } };
#define RANGE_CNT0 (sizeof(ranges0) / sizeof(*ranges0))

// Pad helper for aligned_alloc
static inline size_t PadToAlignment(size_t n, size_t alignment) {
    return (n + alignment - 1) / alignment * alignment;
}

class AtanAfTest : public ::testing::Test {
protected:
    float* input_     = nullptr;
    float* ref_output_= nullptr;
    float* output_    = nullptr;

    void SetUp() override {
        const size_t alignment = 128;
        const size_t bytes = PadToAlignment(sizeof(float) * ARR_LEN, alignment);

        input_      = static_cast<float*>(::aligned_alloc(alignment, bytes));
        ref_output_ = static_cast<float*>(::aligned_alloc(alignment, bytes));
        output_     = static_cast<float*>(::aligned_alloc(alignment, bytes));

        ASSERT_NE(input_, nullptr);
        ASSERT_NE(ref_output_, nullptr);
        ASSERT_NE(output_, nullptr);

        // Legacy macro to populate input
        INIT_INPUT_FLOAT(input_, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);
        // Reference output
        for (uint32_t i = 0; i < ARR_LEN; ++i) {
            ref_output_[i] = std::atan(input_[i]);
        }
    }

    void TearDown() override {
        free(input_);
        free(ref_output_);
        free(output_);
    }
};

TEST_F(AtanAfTest, LegacyErrorPercentBehavior) {
    uint32_t pass = 0, fail = 0;

    // Legacy loop runs once with i = ARR_LEN
    for (uint32_t i = ARR_LEN; i <= ARR_LEN; ++i) {
        std::memset(output_, 0, sizeof(*output_) * ARR_LEN);
        qhmath_hvx_atan_af(input_, output_, i);

        for (uint32_t j = 0; j < i; ++j) {
            float error_percent = (ref_output_[j] - output_[j]) / (ref_output_[j]) * 100.0f;
            if (error_percent > 5.0f) {
                std::printf(
                    "Error:\tx = { %.7f }\n "
                    "qhmath_hvx_atan_af(x) = %.7f\n OK = %.7f \n"
                    "error_percent = %2.5f \n"
                    "vector length = %u \n i = %u\n",
                    input_[j], output_[j], ref_output_[j], error_percent, i, j);
                ++fail;
            } else {
                ++pass;
            }
        }
    }

    std::printf("%s ", (fail == 0) ? "PASSED" : "FAILED");
    std::printf("(%u tests passed, %u failed)\n", pass, fail);
    if (fail > 0) {
        FAIL() << "Legacy threshold exceeded: " << fail << " failures";
    } else {
        SUCCEED();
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
/**
 * GoogleTest Wrapper (corrected) for test_atan_af.c
 * --------------------------------------------------
 * This file corrects the function signature usage for qhmath_atan_af.
 * Per the original C test, qhmath_atan_af takes THREE parameters:
 *   (const float* input, float* output, uint32_t length) -> int32_t
 * and returns 0 on success, -1 on invalid parameters. (see test_atan_af.c) 
 *
 * The previous wrapper you shared used FOUR parameters mistakenly. This
 * wrapper restores the correct 3-parameter calls and preserves original
 * coverage: invalid parameter matrix, special values, range-based accuracy,
 * and random/boundary tests, using scalar qhmath_atan_f as the reference.
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhmath.h"

#ifndef ARR_LEN
#define ARR_LEN 128  // use 128 by default; override if your harness defines ARR_LEN
#endif

struct Range { float lo; float hi; };
static const Range ranges[] = {
    {-9.0f, -1.178f},
    {-0.392699f, 0.392699f},
    {-1.178f, -0.392699f},
    { 0.392699f, 1.178f},
    { 1.178f, 9.0f}
};
static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);
static const float spec_values[] = {0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN};
static const size_t NUM_SPEC = sizeof(spec_values) / sizeof(spec_values[0]);

class AtanAfTest : public ::testing::Test {
protected:
    float input[ARR_LEN];
    float output[ARR_LEN];
    float reference[ARR_LEN];

    void SetUp() override {
        std::srand(12345);
        // Default sweep around near-zero range
        fillRanges(input, ARR_LEN);
    }

public:
    static void fillRanges(float* arr, uint32_t len) {
        for (uint32_t i = 0; i < len; ++i) {
            const Range& r = ranges[i % RANGE_CNT];
            float t = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
            arr[i] = r.lo + t * (r.hi - r.lo);
        }
    }

    static void genRef(const float* in, float* ref, uint32_t len) {
        for (uint32_t i = 0; i < len; ++i) {
            // Prefer library scalar reference if available
            #ifdef qhmath_atan_f
            ref[i] = qhmath_atan_f(in[i]);
            #else
            ref[i] = std::atan(in[i]);
            #endif
        }
    }
};

// ---------------- Invalid parameter matrix (explicit, 7 invalid + 1 valid) ----------------
TEST(AtanAfTestSuite, InvalidInputsExplicit) {
    float in_buf[ARR_LEN];
    float out_buf[ARR_LEN];
    AtanAfTest::fillRanges(in_buf, ARR_LEN);

    // 1) length = 0
    EXPECT_EQ(qhmath_atan_af(in_buf, out_buf, 0), -1);

    // 2) output = nullptr, len valid
    EXPECT_EQ(qhmath_atan_af(in_buf, nullptr, ARR_LEN), -1);

    // 3) output = nullptr, len = 0
    EXPECT_EQ(qhmath_atan_af(in_buf, nullptr, 0), -1);

    // 4) input = nullptr, len valid
    EXPECT_EQ(qhmath_atan_af(nullptr, out_buf, ARR_LEN), -1);

    // 5) input = nullptr, len = 0
    EXPECT_EQ(qhmath_atan_af(nullptr, out_buf, 0), -1);

    // 6) input = nullptr, output = nullptr, len valid
    EXPECT_EQ(qhmath_atan_af(nullptr, nullptr, ARR_LEN), -1);

    // 7) input = nullptr, output = nullptr, len = 0
    EXPECT_EQ(qhmath_atan_af(nullptr, nullptr, 0), -1);

    // 8) Valid case
    float out_ok[ARR_LEN];
    EXPECT_EQ(qhmath_atan_af(in_buf, out_ok, ARR_LEN), 0);
}

// ---------------- Special values at head of buffer ----------------
TEST_F(AtanAfTest, SpecialValues) {
    for (size_t i = 0; i < NUM_SPEC && i < ARR_LEN; ++i) {
        input[i] = spec_values[i];
    }
    if (NUM_SPEC < ARR_LEN) {
        fillRanges(input + NUM_SPEC, ARR_LEN - NUM_SPEC);
    }
    genRef(input, reference, ARR_LEN);
    ASSERT_EQ(qhmath_atan_af(input, output, ARR_LEN), 0);

    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        float expv = reference[i];
        if (std::isnan(expv)) {
            EXPECT_TRUE(std::isnan(output[i])) << "index " << i;
        } else {
            EXPECT_FLOAT_EQ(output[i], expv) << "index " << i;
            if (expv == 0.0f) {
                EXPECT_EQ(std::signbit(output[i]), std::signbit(expv)) << "index " << i << " zero sign mismatch";
            }
        }
    }
}

// ---------------- Range-based accuracy (iterate each defined interval) ----------------
TEST_F(AtanAfTest, RangeAccuracy) {
    for (const auto& r : ranges) {
        for (uint32_t i = 0; i < ARR_LEN; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(ARR_LEN - 1);
            input[i] = r.lo + t * (r.hi - r.lo);
        }
        genRef(input, reference, ARR_LEN);
        ASSERT_EQ(qhmath_atan_af(input, output, ARR_LEN), 0);
        for (uint32_t i = 0; i < ARR_LEN; ++i) {
            float expv = reference[i];
            if (std::isnan(expv)) {
                EXPECT_TRUE(std::isnan(output[i])) << "index " << i;
            } else {
                EXPECT_FLOAT_EQ(output[i], expv) << "index " << i;
            }
        }
    }
}

// ---------------- Random wide range ----------------
TEST_F(AtanAfTest, RandomWideRange) {
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        float r = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
        input[i] = -10.0f + 20.0f * r; // [-10, 10]
    }
    genRef(input, reference, ARR_LEN);
    ASSERT_EQ(qhmath_atan_af(input, output, ARR_LEN), 0);
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_FLOAT_EQ(output[i], reference[i]) << "index " << i;
    }
}

// ---------------- Boundary cases around 0 and large magnitudes ----------------
TEST_F(AtanAfTest, BoundaryCases) {
    float in2[] = { -1e10f, -1000.0f, -1.0f, -1e-6f, 0.0f, 1e-6f, 1.0f, 1000.0f, 1e10f };
    float out2[sizeof(in2)/sizeof(in2[0])];
    float ref2[sizeof(in2)/sizeof(in2[0])];
    genRef(in2, ref2, static_cast<uint32_t>(sizeof(in2)/sizeof(in2[0])));
    ASSERT_EQ(qhmath_atan_af(in2, out2, static_cast<uint32_t>(sizeof(in2)/sizeof(in2[0]))), 0);
    for (size_t i = 0; i < sizeof(in2)/sizeof(in2[0]); ++i) {
        EXPECT_FLOAT_EQ(out2[i], ref2[i]) << "index " << i;
    }
}

// Note: Remove this main() if you link against gtest_main to avoid duplicate symbol errors.
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
