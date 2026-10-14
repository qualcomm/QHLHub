/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_copysign_af.cpp

@brief
    Accuracy test for qhmath_hvx_copysign_af (vector) and
                qhmath_copysign_af (scalar) function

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

// NOTE: qhmath_hvx_copysign_af takes (input, y, output, size) while
// qhmath_copysign_af takes (input, output, size, y). The dispatcher
// below exposes a single canonical (input, output, size, y) order and
// reorders the arguments for the HVX call.
static int32_t qhl_copysign_af(float *input, float *output, uint32_t size, float y) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_copysign_af(input, y, output, size);
#else
    return qhmath_copysign_af(input, output, size, y);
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
    { -10.0f, 10.0f }
    #else
    { -1000.0f, -100.0f },
    { -100.0f,   100.0f },
    {  100.0f,  1000.0f }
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

// y values to copy the sign from (matches legacy vector/scalar tests: +1.0f / -1.0f)
static const float y_arr[2] = { -1.0f, 1.0f };

static void fill_random_input(float *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];
        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

static void generate_ref_output(const float *in, float y, float *out, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = std::copysignf(std::fabs(in[i]), y);
    }
}

TEST(CopysignHVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_copysign_af(nullptr, output, ARR_LEN, 1.0f), -1);
    EXPECT_EQ(qhl_copysign_af(input, nullptr, ARR_LEN, 1.0f), -1);
    EXPECT_EQ(qhl_copysign_af(nullptr, nullptr, ARR_LEN, 1.0f), -1);
    EXPECT_EQ(qhl_copysign_af(input, output, 0, 1.0f), -1);
}

TEST(CopysignHVXTest, ValidInputs) {
    fill_random_input(input, ARR_LEN);

    const float tolerance = 1e-6f;

    for (float y : y_arr) {
        std::fill(output, output + ARR_LEN, 0.0f);
        std::fill(ref, ref + ARR_LEN, 0.0f);

        generate_ref_output(input, y, ref, ARR_LEN);

        EXPECT_EQ(qhl_copysign_af(input, output, ARR_LEN, y), 0);

        for (size_t i = 0; i < ARR_LEN; ++i) {
            EXPECT_NEAR(output[i], ref[i], tolerance)
                << "Index " << i
                << " Input " << input[i]
                << " y " << y;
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
