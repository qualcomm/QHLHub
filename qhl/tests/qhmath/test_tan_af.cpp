/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_tan_af.cpp

@brief
    Accuracy test for qhmath_hvx_tan_af (vector) and
                qhmath_tan_af (scalar) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <iostream>

#if RUN_ON_HVX == 1
#include "qhmath_hvx.h"
#endif
// qhmath_tan_f (scalar reference used to generate expected output) is
// declared here regardless of build variant.
#include "qhmath.h"

static int32_t qhl_tan_af(float *input, float *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_tan_af(input, output, size);
#else
    return qhmath_tan_af(input, output, size);
#endif
}

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

struct range_t {
    float lo;
    float hi;
};

// tan(x) has poles at x = pi/2 + k*pi; the wide legacy scalar ranges below
// deliberately straddle several of those poles (large/Inf reference values
// are handled via the isnan/isinf-aware comparison below). The HVX ranges
// also straddle +/-pi/2 and +/-3pi/2.
static const range_t ranges[] = {
    #if (RUN_ON_HVX != 1)
    { -128000.0f, -31.4f },
    {    -31.4f,   -6.28f },
    {     -6.28f,  -3.14f },
    {     -3.14f,   0.0f  },
    {      0.0f,    3.14f },
    {      3.14f,   6.28f },
    {      6.28f,  31.4f },
    {     31.4f, 128000.0f }
    #else
    { -6.3f, -1.0f },
    { -1.0f,  1.0f },
    {  1.0f,  6.3f }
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
        out[i] = (float)tanf(in[i]);
    }
}

TEST(TanHVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_tan_af(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_tan_af(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_tan_af(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_tan_af(input, output, 0), -1);
}

TEST(TanHVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    fill_random_input(input , ARR_LEN );

    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_tan_af(input, output, ARR_LEN), 0);

#if (RUN_ON_HVX == 1)
    // Absolute tolerance from the legacy HVX accuracy test.
    const float tolerance = 0.1f;
#else
    const float tolerance = 1e-5f;
#endif

    for (size_t i = 0; i < ARR_LEN; ++i) {
        if (std::isnan(ref[i])) {
            EXPECT_TRUE(std::isnan(output[i])) << "Index " << i << " expected NaN";
        } else if (std::isinf(ref[i])) {
            EXPECT_TRUE(std::isinf(output[i]) &&
                        (std::signbit(ref[i]) == std::signbit(output[i])))
                << "Index " << i << " expected " << ref[i];
        } else {
            // tan() grows very rapidly near ±p/2, so scale tolerance with the reference value.
            float scaled_tol = tolerance * std::max(1.0f, std::fabs(ref[i]));
            EXPECT_NEAR(output[i], ref[i], scaled_tol)
                << "Index " << i << " Input " << input[i];
        }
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
