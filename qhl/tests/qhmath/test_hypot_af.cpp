/**=============================================================================
 @file     test_hypot_af.cpp
 @brief     Accuracy test for qhmath_hvx_hypot_af(vector) function
 Copyright (c) 2026 Qualcomm Technologies Incorporated.
 All Rights Reserved.
 Qualcomm Proprietary and Confidential.
 =============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#if (RUN_ON_HVX==1)
    #include "qhmath_hvx.h"
#endif

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_hypot_af(float *input_a, float *input_b, float *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_hypot_af(input_a, input_b, output, size);
#else
    return 0;
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_t {
    float lo;
    float hi;
};

// safe ranges
static const range_t ranges[] = {
    { -10.0f, -1.0f },
    { -1.0f,   1.0f },
    {  1.0f,  10.0f }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

// global test arrays
static float a[ARR_LEN] __attribute__((aligned(128)));
static float b[ARR_LEN] __attribute__((aligned(128)));
static float output[ARR_LEN] __attribute__((aligned(128)));
static float ref[ARR_LEN];

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Random input generator
static void fill_random_input(float *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];
        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

// Reference output generator
static void generate_ref_output(const float *a,
                                const float *b,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = sqrtf(a[i] * a[i] + b[i] * b[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(HypotHVXTest, InvalidInputs) {
    fill_random_input(a, ARR_LEN);
    fill_random_input(b, ARR_LEN);

    EXPECT_EQ(qhl_hypot_af(nullptr, b, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_hypot_af(a, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_hypot_af(a, b, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_hypot_af(nullptr, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_hypot_af(a, b, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(HypotHVXTest, ValidInputs) {
    std::fill(a, a + ARR_LEN, 0.0f);
    std::fill(b, b + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    fill_random_input(a, ARR_LEN);
    fill_random_input(b, ARR_LEN);

    generate_ref_output(a, b, ref, ARR_LEN);

    EXPECT_EQ(qhl_hypot_af(a, b, output, ARR_LEN), 0);

    // hypot behaves like sqrt ? moderate tolerance
    const float tolerance = 1e-3f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(output[i], ref[i], tolerance)
            << "Index " << i
            << " A " << a[i]
            << " B " << b[i]
            << " Output " << output[i]
            << " Ref " << ref[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
  #if __HEXAGON_ARCH__ >= 68
    return RUN_ALL_TESTS();
  #else
    std::cout << "HVX float not supported for this architecture\n";
    return 0;
  #endif
#else
    std::cout << "No scalar kernel supported for qhl_hypot_af\n";
    return 0;
#endif
}
