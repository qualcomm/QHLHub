/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_acos_af.cpp

@brief
    Accuracy test for qhmath_hvx_acos_af (vector) and 
                qhmath_acos_af (scalar) function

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

static int32_t qhl_acos_af(float *input, float *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_acos_af(input, output, size);
#else
    return qhmath_acos_af(input, output, size);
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

// acos valid domain
static const range_t ranges[] = {
    { -1.0f, 1.0f }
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

// Reference output generator
static void generate_ref_output(const float *in,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = acosf(in[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(AcosHVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_acos_af(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_acos_af(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_acos_af(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_acos_af(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(AcosHVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_acos_af(input, output, ARR_LEN), 0);

#if (RUN_ON_HVX == 1)
    // TODO: This error threshold is only for sdk 4.2, we will fix it in the next release.
    const float error_percent_threshold = 10.5f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        float error_percent = std::fabs((ref[i] - output[i]) / ref[i]) * 100.0f;
        EXPECT_LE(error_percent, error_percent_threshold)
            << "Index " << i
            << " Input " << input[i];
    }
#else
    const float tolerance = 1e-4f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(output[i], ref[i], tolerance)
            << "Index " << i
            << " Input " << input[i];
    }
#endif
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
