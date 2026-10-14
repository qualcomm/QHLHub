/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_div_af.cpp

@brief
    Accuracy test for qhmath_hvx_div_af (vector) and
                qhmath_div_af (scalar) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <iostream>

#if RUN_ON_HVX == 1
#include "qhmath_hvx.h"
#endif
// qhmath_div_f (scalar reference used to generate expected output) is
// declared here regardless of build variant.
#include "qhmath.h"

// div_af takes two input arrays (numerator, denominator) rather than one.
static int32_t qhl_div_af(float *input_num, float *input_den, float *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_div_af(input_num, input_den, output, size);
#else
    return qhmath_div_af(input_num, input_den, output, size);
#endif
}

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

struct range_t {
    float lo;
    float hi;
};

// Numerator ranges
static const range_t ranges_num[] = {
    #if (RUN_ON_HVX != 1)
    { -1e+3f, 1e+3f }
    #else
    { -100.0f, -1.0f   },
    { -1.0f,   -0.0f   },
    {  0.0f,    1.0f   },
    {  1.0f,    100.0f },
    { -50.0f,  -0.0f   },
    {  0.0f,    50.0f  },
    {  0.0f,    5.0f   },
    {  5.0f,    20.0f  }
    #endif
};

// Denominator ranges
static const range_t ranges_den[] = {
    #if (RUN_ON_HVX != 1)
    { -1e+3f, 1e+3f }
    #else
    { -100.0f, -1.0f   },
    { -1.0f,   -0.0f   },
    {  0.0f,    1.0f   },
    {  1.0f,    100.0f },
    {  50.0f,   0.0f   },
    { -0.0f,   -50.0f  },
    {  5.0f,    20.0f  },
    {  0.0f,    5.0f   }
    #endif
};

#if (RUN_ON_HVX == 1)
static float input_num[ARR_LEN] __attribute__((aligned(128)));
static float input_den[ARR_LEN] __attribute__((aligned(128)));
static float output[ARR_LEN] __attribute__((aligned(128)));
static float ref[ARR_LEN];
#else
static float_a8_t input_num[ARR_LEN];
static float_a8_t input_den[ARR_LEN];
static float_a8_t output[ARR_LEN];
static float_a8_t ref[ARR_LEN];
#endif

static const size_t RANGE_CNT_NUM = sizeof(ranges_num) / sizeof(ranges_num[0]);
static const size_t RANGE_CNT_DEN = sizeof(ranges_den) / sizeof(ranges_den[0]);

static void fill_random_num(float *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges_num[i % RANGE_CNT_NUM];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

static void fill_random_den(float *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges_den[i % RANGE_CNT_DEN];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

static void generate_ref_output(const float *num, const float *den, float *out, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = (num[i])/ (den[i]);
    }
}

TEST(DivHVXTest, InvalidInputs) {
    fill_random_num(input_num, ARR_LEN);
    fill_random_den(input_den, ARR_LEN);

    EXPECT_EQ(qhl_div_af(nullptr, input_den, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_af(input_num, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_af(input_num, input_den, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_af(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_af(input_num, input_den, output, 0), -1);
}

TEST(DivHVXTest, ValidInputs) {
    std::fill(input_num, input_num + ARR_LEN, 0.0f);
    std::fill(input_den, input_den + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    fill_random_num(input_num, ARR_LEN);
    fill_random_den(input_den, ARR_LEN);

    generate_ref_output(input_num, input_den, ref, ARR_LEN);

    EXPECT_EQ(qhl_div_af(input_num, input_den, output, ARR_LEN), 0);

#if (RUN_ON_HVX == 1)
    const float tolerance = 0.1f;
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(output[i], ref[i], tolerance)
            << "Index " << i
            << " Num " << input_num[i]
            << " Den " << input_den[i];
    }
#else
    const float tolerance = 1e-5f;
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(output[i], ref[i], tolerance) << "Index " << i;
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
