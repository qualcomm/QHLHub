/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_sigmoid_af.cpp

@brief
    Accuracy test for qhmath_sigmoid_af(scalar) function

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

static int32_t qhl_sigmoid_af(float_a8_t *input, float_a8_t *output, uint32_t size)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_sigmoid_af(input, output, size);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_t {
    float lo;
    float hi;
};

// Ranges taken from sigmoid reference file
static const range_t ranges[] = {
    {-100.0f, -88.0f},
    {-88.0f, -10.0f},
    {-10.0f, -1.0f},
    {-1.0f, 0.0f},
    {0.0f, 1.0f},
    {1.0f, 10.0f},
    {10.0f, 88.0f},
    {88.0f, 100.0f}
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Random input generator
static void fill_random_input(float_a8_t *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];
        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

// Reference output (scalar sigmoid)
static void generate_ref_output(const float_a8_t *in,
                                float_a8_t *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = 1.0f / (1.0f + std::exp(-in[i]));
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(SigmoidTest, InvalidInputs) {
    float_a8_t input[ARR_LEN];
    float_a8_t output[ARR_LEN];

    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_sigmoid_af(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_sigmoid_af(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_sigmoid_af(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_sigmoid_af(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(SigmoidTest, ValidInputs) {
    float_a8_t input[ARR_LEN];
    float_a8_t output[ARR_LEN];
    float_a8_t ref[ARR_LEN];

    std::fill(input, input + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    // Fill input with random values
    fill_random_input(input, ARR_LEN);

    // Generate reference output
    generate_ref_output(input, ref, ARR_LEN);

    // Execute vector function
    EXPECT_EQ(qhl_sigmoid_af(input, output, ARR_LEN), 0);

    // Validate results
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
    std::cout<<"Kernel not supported for vector qhl_sigmoid_af"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
