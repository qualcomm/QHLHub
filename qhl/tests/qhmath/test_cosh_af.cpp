/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_cosh_af.cpp

@brief
    Accuracy test for qhmath_hvx_cosh_af (vector) and
                qhmath_cosh_af (scalar) function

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

static int32_t qhl_cosh_af(float *input, float *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_cosh_af(input, output, size);
#else
    return qhmath_cosh_af(input, output, size);
#endif
}

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

struct range_t {
    float lo;
    float hi;
};

static const range_t ranges[] = {
    #if (RUN_ON_HVX != 1)
    {  0.0f,     0.0002f },
    {  0.0002f,  0.2f },
    {  0.2f,     0.69f },
    {  0.69f,    10.0f },
    {  10.0f,    80.0f }
    #else
    { -80.0f, 80.0f }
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

static void fill_random_input(float *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];
        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

static void generate_ref_output(const float *in, float *out, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = std::cosh(in[i]);
    }
}

TEST(CoshHVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_cosh_af(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_cosh_af(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_cosh_af(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_cosh_af(input, output, 0), -1);
}

TEST(CoshHVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_cosh_af(input, output, ARR_LEN), 0);

#if (RUN_ON_HVX == 1)
    // Legacy vector test tolerates up to 5% relative error.
    const float error_percent_threshold = 5.0f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        // Both reference and kernel legitimately saturate to +Inf for
        // large-magnitude inputs; treat matching Infs as a pass to avoid
        // a spurious Inf/Inf -> NaN relative-error computation.
        if (std::isinf(ref[i]) && std::isinf(output[i])) {
            EXPECT_EQ((ref[i] > 0), (output[i] > 0)) << "Index " << i << " Input " << input[i];
            continue;
        }
        float error_percent = std::fabs((ref[i] - output[i]) / ref[i]) * 100.0f;
        EXPECT_LE(error_percent, error_percent_threshold)
            << "Index " << i << " Input " << input[i];
    }
#else
    const float tolerance = 1e-4f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        if (std::isinf(ref[i]) && std::isinf(output[i])) {
            EXPECT_EQ((ref[i] > 0), (output[i] > 0)) << "Index " << i << " Input " << input[i];
            continue;
        }
        float diff = std::fabs(output[i] - ref[i]);
        if (std::fabs(ref[i]) > 1.0f) {
            diff /= std::fabs(ref[i]);
        }
        EXPECT_LE(diff, tolerance) << "Index " << i << " Input " << input[i];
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
