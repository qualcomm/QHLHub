/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_rsqrt_af.cpp

@brief
    Accuracy test for qhmath_hvx_rsqrt_af (vector) and
                qhmath_rsqrt_af (scalar) function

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

static int32_t qhl_rsqrt_af(float *input, float *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_rsqrt_af(input, output, size);
#else
    return qhmath_rsqrt_af(input, output, size);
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

#if (RUN_ON_HVX == 1)
static const range_t ranges[] = {
    { 0.0f, 10.0f },
    { 10.0f, 100.0f }
};
#else
static const range_t ranges[] = {
    { 0.0f, 1.0f },
    { 1.0f, 10.0f },
    { 10.0f, 1000.0f },
    { 1000.0f, 10000.0f }
};
#endif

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

static void fill_random_input(float *arr, size_t len) {
    size_t start = 0;
    for (size_t i = start; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];
        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

static void generate_ref_output(const float *in,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = 1.0f / std::sqrt(in[i]);
    }
}
/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(RsqrtAfTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_rsqrt_af(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_rsqrt_af(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_rsqrt_af(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_rsqrt_af(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(RsqrtAfTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_rsqrt_af(input, output, ARR_LEN), 0);

#if (RUN_ON_HVX == 1)
    const float tolerance_abs = 0.001f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(output[i], ref[i], tolerance_abs)
            << "Index " << i << " Input " << input[i];
    }
#else
    const float tolerance_rel = 1e-4f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        float rel_err = std::fabs((output[i] - ref[i]) / ref[i]);
        EXPECT_LE(rel_err, tolerance_rel)
            << "Index " << i << " Input " << input[i]
            << " expected " << ref[i] << ", got " << output[i]
            << ", rel_err " << rel_err;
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
