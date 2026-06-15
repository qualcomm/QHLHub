#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_atan2_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_atan2_af (vectorized atan2) with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid arrays of length ARR_LEN)
 *   - Typical flow (random ranges for numerator and denominator)
 *   - Boundary checks (special values like INF, NAN, 0)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF4_INIT_SPEC_VAL / TEST_AF4_INIT_INPUT -> Replaced by
 *     explicit initialization of special values and random fill helpers.
 *   - TEST_GEN_REF_AF4(qhmath_atan2_f) -> Replaced by generateReference()
 *     which calls the scalar qhmath_atan2_f for each element.
 *   - TEST_EXEC_PARAM_AF4 / TEST_EXEC_ACC_AF4 -> Replaced by direct calls
 *     to qhmath_atan2_af inside TEST cases and EXPECT_* assertions.
 *   - Loops over test_data array -> Replaced by explicit EXPECT_EQ checks
 *     for representative invalid scenarios.
 */

#include "qhmath.h"
#include "gtest/gtest.h"
#include <cstdlib>
#include <cstdint>
#include <cmath>

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* Range definitions for random input generation */
typedef struct {
    float lo;
    float hi;
} range_t;

static const range_t ranges0[] = {
    { -10000.0f, 0.0f },
    { -1.0f,    1.0f },
    { 0.0f,    10000.0f }
};

static const range_t ranges1[] = {
    { 1.71f,   3.14f },
    { -1.71f,  1.71f },
    { -1.71f, -3.14f }
};

static const size_t RANGE0_CNT = sizeof(ranges0) / sizeof(ranges0[0]);
static const size_t RANGE1_CNT = sizeof(ranges1) / sizeof(ranges1[0]);

/* Helper: fill an array with random values taken from the supplied ranges */
static void fill_random(float *arr, uint32_t len, const range_t *ranges, size_t range_cnt) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % range_cnt];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* Helper: generate reference output using the scalar version */
static void generateReference(const float *in1, const float *in2, float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = qhmath_atan2_f(in1[i], in2[i]);
    }
}

/* Test fixture to share buffers */
class Atan2AFTest : public ::testing::Test {
protected:
    float input1[ARR_LEN];
    float input2[ARR_LEN];
    float output[ARR_LEN];
    float reference[ARR_LEN];

    void SetUp() override {
        /* Populate inputs with a mix of random values and special values */
        fill_random(input1, ARR_LEN, ranges0, RANGE0_CNT);
        fill_random(input2, ARR_LEN, ranges1, RANGE1_CNT);

        /* Insert a few special values at deterministic positions */
        static const float special_vals[] = { 0.0f, -0.0f, -INFINITY, INFINITY, NAN };
        for (size_t i = 0; i < sizeof(special_vals)/sizeof(special_vals[0]); ++i) {
            input1[i] = special_vals[i];
            input2[i] = special_vals[i];
        }

        generateReference(input1, input2, reference, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid input tests – mirror the exhaustive list from test_data[] */
TEST_F(Atan2AFTest, InvalidInputs) {
    // length = 0
    EXPECT_EQ(qhmath_atan2_af(input1, input2, output, 0), -1);

    // nullptr output
    EXPECT_EQ(qhmath_atan2_af(input1, input2, nullptr, ARR_LEN), -1);

    // nullptr input1
    EXPECT_EQ(qhmath_atan2_af(nullptr, input2, output, ARR_LEN), -1);

    // nullptr input2
    EXPECT_EQ(qhmath_atan2_af(input1, nullptr, output, ARR_LEN), -1);

    // both inputs nullptr
    EXPECT_EQ(qhmath_atan2_af(nullptr, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhmath_atan2_af(nullptr, nullptr, nullptr, ARR_LEN), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid input test – compare vector result against scalar reference */
TEST_F(Atan2AFTest, ValidInput) {
    EXPECT_EQ(qhmath_atan2_af(input1, input2, output, ARR_LEN), 0);

    // Allow a small tolerance; the exact tolerance depends on the implementation.
    const float tolerance = 1e-5f;
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        // NaN comparisons: both should be NaN
        if (std::isnan(reference[i])) {
            EXPECT_TRUE(std::isnan(output[i])) << "index " << i;
        } else {
            EXPECT_NEAR(output[i], reference[i], tolerance) << "index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
