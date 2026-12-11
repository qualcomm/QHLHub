/*
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <iostream>

#if RUN_ON_HVX == 1
#include "qhmath_hvx.h"
#endif
#include "qhmath.h"

static int32_t qhl_exp_af(float *input, float *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_exp_af(input, output, size);
#else
    return qhmath_exp_af(input, output, size);
#endif
}

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_t {
    float lo;
    float hi;
};

// exp input ranges (from legacy ranges0[])
static const range_t ranges[] = {
#if (RUN_ON_HVX != 1)
    { -200.0f, -38.5f },
    {  -38.5f,   0.0f },
    {    0.0f,  38.5f },
    {   38.5f, 200.0f }
#else
    { -10.0f, -5.0f },
    {  -5.0f,  0.0f },
    {   0.0f,  5.0f },
    {   5.0f, 10.0f }
#endif
};

#if (RUN_ON_HVX == 1)
static float input[ARR_LEN] __attribute__((aligned(128)));
static float output[ARR_LEN] __attribute__((aligned(128)));
static float ref[ARR_LEN];
#else
static float_a8_t input[ARR_LEN];
static float_a8_t output[ARR_LEN];
static float_a8_t ref[ARR_LEN];
#endif

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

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

// Reference output generator. Uses the scalar qhmath_exp_f() helper (declared
// in qhmath.h) as the reference for both build variants.
static void generate_ref_output(const float *in,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = std::expf(in[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(ExpHVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_exp_af(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_exp_af(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_exp_af(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_exp_af(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(ExpHVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_exp_af(input, output, ARR_LEN), 0);

#if (RUN_ON_HVX == 1)
    // Matches the tolerance used by the legacy vector test (0.01%).
    const float error_percent_threshold = 0.01f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        float error_percent = std::fabs((ref[i] - output[i]) / ref[i]) * 100.0f;
        EXPECT_LE(error_percent, error_percent_threshold)
            << "Index " << i
            << " Input " << input[i];
    }
#else
    const float tolerance = 1e-5f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(output[i], ref[i], tolerance)
            << "Index " << i
            << " Input " << input[i];
    }
#endif
}

/* -------------------------------------------------------------------------- */
/* Overflow / Underflow Test                                                  */
/* -------------------------------------------------------------------------- */

#if (RUN_ON_HVX == 1)
TEST(ExpHVXTest, OverflowUnderflow) {
    // exp(88.72f) is the largest finite float; above it the result is +inf.
    const float big[] = { 88.8f, 89.0f, 100.0f, 200.0f, 1000.0f };
    const float tiny[] = { -104.0f, -200.0f, -1000.0f };
    const size_t n_big = sizeof(big) / sizeof(big[0]);
    const size_t n_tiny = sizeof(tiny) / sizeof(tiny[0]);

    std::fill(input, input + ARR_LEN, 0.0f);
    for (size_t i = 0; i < ARR_LEN; ++i) {
        input[i] = (i & 1) ? big[i % n_big] : tiny[i % n_tiny];
    }

    EXPECT_EQ(qhl_exp_af(input, output, ARR_LEN), 0);

    for (size_t i = 0; i < ARR_LEN; ++i) {
        if (i & 1) {
            EXPECT_TRUE(std::isinf(output[i]) && output[i] > 0.0f)
                << "Index " << i << " Input " << input[i] << " Output " << output[i];
        } else {
            EXPECT_EQ(output[i], 0.0f)
                << "Index " << i << " Input " << input[i] << " Output " << output[i];
        }
    }
}
#endif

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
    return RUN_ALL_TESTS();
#endif
}
