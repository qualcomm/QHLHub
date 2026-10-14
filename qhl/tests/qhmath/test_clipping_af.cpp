/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_clipping_af.cpp

@brief
    Accuracy test for qhmath_hvx_clipping_af (vector) and
                qhmath_clipping_af (scalar) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <iostream>

#if RUN_ON_HVX == 1
#include "qhmath_hvx.h"
#else
#include "qhmath.h"
#endif

static int32_t qhl_clipping_af(float *input, float *output, uint32_t size,
                                float low_level, float high_level) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_clipping_af(input, output, size, low_level, high_level);
#else
    return qhmath_clipping_af(input, output, size, low_level, high_level);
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

// clipping test range and clip bounds (from reference)
static const range_t ranges[] = {
    #if (RUN_ON_HVX != 1)
    { -10.0f, 10.0f }
    #else
    { -1000.0f, -100.0f },
    { -100.0f,   100.0f },
    {  100.0f,  1000.0f }
    #endif
};

#if (RUN_ON_HVX == 1)
static const float low_level  = -110.0f;
static const float high_level =  110.0f;
static float input[ARR_LEN] __attribute__((aligned(128)));
static float output[ARR_LEN] __attribute__((aligned(128)));
static float ref[ARR_LEN];
#else
static const float low_level  = -1.1f;
static const float high_level =  3.3f;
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

// Reference output generator
static void generate_ref_output(const float *in,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        float val = in[i];
        if (val < low_level) {
            val = low_level;
        } else if (val > high_level) {
            val = high_level;
        }
        out[i] = val;
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(ClippingHVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_clipping_af(nullptr, output, ARR_LEN, low_level, high_level), -1);
    EXPECT_EQ(qhl_clipping_af(input, nullptr, ARR_LEN, low_level, high_level), -1);
    EXPECT_EQ(qhl_clipping_af(nullptr, nullptr, ARR_LEN, low_level, high_level), -1);
    EXPECT_EQ(qhl_clipping_af(input, output, 0, low_level, high_level), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(ClippingHVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_clipping_af(input, output, ARR_LEN, low_level, high_level), 0);

    // clipping should match exactly, but keeping small tolerance
    const float tolerance = 1e-6f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(output[i], ref[i], tolerance)
            << "Index " << i
            << " Input " << input[i];
    }
}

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
