/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_atan2_af.cpp

@brief
    Accuracy test for qhmath_atan2_af(scalar) function

=============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <iostream>
#if (RUN_ON_HVX!=1)
#include "qhmath.h"
#else
#define float_a8_t __attribute__ ((__aligned__(8))) float      /**< 8-byte aligned float */
#endif

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Scalar wrapper helper APIs                                                 */
/* -------------------------------------------------------------------------- */

static int32_t qhl_atan2_af(float_a8_t *input_x, float_a8_t *input_y,
                             float_a8_t *output, uint32_t size)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_atan2_af(input_x, input_y, output, size);
#endif
}

// static float qhl_atan2_f(float x, float y)
// {
// #if (RUN_ON_HVX == 1)
//     return 0;
// #else
//     return qhmath_atan2_f(x, y);
// #endif
// }

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_t {
    float lo;
    float hi;
};

// Ranges from reference
static const range_t ranges_y[] = {
    {-10000.0f, 0.0f},
    {-1.0f, 1.0f},
    {0.0f, 10000.0f}
};

static const range_t ranges_x[] = {
    {1.71f, 3.14f},
    {-1.71f, 1.71f},
    {-1.71f, -3.14f}
};

static const size_t RANGE_CNT_Y = sizeof(ranges_y) / sizeof(ranges_y[0]);
static const size_t RANGE_CNT_X = sizeof(ranges_x) / sizeof(ranges_x[0]);

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Random input generator for y
static void fill_random_input_y(float_a8_t *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges_y[i % RANGE_CNT_Y];
        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

// Random input generator for x
static void fill_random_input_x(float_a8_t *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges_x[i % RANGE_CNT_X];
        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

// Reference output
static void generate_ref_output(const float_a8_t *y,
                                const float_a8_t *x,
                                float_a8_t *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = std::atan2(y[i], x[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(Atan2Test, InvalidInputs) {
    float_a8_t y[ARR_LEN];
    float_a8_t x[ARR_LEN];
    float_a8_t output[ARR_LEN];

    fill_random_input_y(y, ARR_LEN);
    fill_random_input_x(x, ARR_LEN);

    EXPECT_EQ(qhl_atan2_af(nullptr, x, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_atan2_af(y, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_atan2_af(y, x, nullptr, ARR_LEN), -1);

    EXPECT_EQ(qhl_atan2_af(nullptr, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_atan2_af(nullptr, x, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_atan2_af(y, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_atan2_af(nullptr, nullptr, nullptr, ARR_LEN), -1);

    EXPECT_EQ(qhl_atan2_af(y, x, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(Atan2Test, ValidInputs) {
    float_a8_t y[ARR_LEN];
    float_a8_t x[ARR_LEN];
    float_a8_t output[ARR_LEN];
    float_a8_t ref[ARR_LEN];

    std::fill(y, y + ARR_LEN, 0.0f);
    std::fill(x, x + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    // Fill inputs
    fill_random_input_y(y, ARR_LEN);
    fill_random_input_x(x, ARR_LEN);

    // Generate reference
    generate_ref_output(y, x, ref, ARR_LEN);

    // Execute function
    EXPECT_EQ(qhl_atan2_af(y, x, output, ARR_LEN), 0);

    // Validate
    const float tolerance = 1e-5f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(output[i], ref[i], tolerance)
            << "Index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_atan2_af"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
