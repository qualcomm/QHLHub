/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_clipping_ah.cpp

@brief
    Accuracy test for qhmath_hvx_clipping_ah (vector) and
                qhmath_clipping_ah (scalar) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
#include <iostream>

#if RUN_ON_HVX == 1
#include "qhmath_hvx.h"
#else
#include "qhmath.h"
#endif

static int32_t qhl_clipping_ah(int16_t *input, int16_t *output, uint32_t size,
                                int16_t low_level, int16_t high_level) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_clipping_ah(input, output, size, low_level, high_level);
#else
    return qhmath_clipping_ah(input, output, size, low_level, high_level);
#endif
}

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_int16_t {
    int16_t lo;
    int16_t hi;
};

// clipping test range and clip bounds (from reference)
static const range_int16_t ranges[] = {
    #if (RUN_ON_HVX != 1)
    { -32000, 32000 }
    #else
    { INT16_MIN, -100 },
    { -100,       100 },
    {  100,  INT16_MAX }
    #endif
};

#if (RUN_ON_HVX == 1)
static const int16_t low_level  = -1010;
static const int16_t high_level =  1010;
static int16_t input[ARR_LEN] __attribute__((aligned(128)));
static int16_t output[ARR_LEN] __attribute__((aligned(128)));
static int16_t ref[ARR_LEN];
#else
static const int16_t low_level  = 256;
static const int16_t high_level = 512;
static int16_a8_t input[ARR_LEN];
static int16_a8_t output[ARR_LEN];
static int16_a8_t ref[ARR_LEN];
#endif

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Random input generator
static void fill_random_input(int16_t *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges[i % RANGE_CNT];
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo) + 1;
        int32_t rnd = rand() % span;
        arr[i] = static_cast<int16_t>(r.lo + rnd);
    }
}

// Reference output generator
static void generate_ref_output(const int16_t *in,
                                int16_t *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        int16_t val = in[i];
        if (val < low_level) {
            val = low_level;
        } else if (val > high_level) {
            val = high_level;
        }
        out[i] = val;
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                        */
/* -------------------------------------------------------------------------- */

TEST(ClippingHVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_clipping_ah(nullptr, output, ARR_LEN, low_level, high_level), -1);
    EXPECT_EQ(qhl_clipping_ah(input, nullptr, ARR_LEN, low_level, high_level), -1);
    EXPECT_EQ(qhl_clipping_ah(nullptr, nullptr, ARR_LEN, low_level, high_level), -1);
    EXPECT_EQ(qhl_clipping_ah(input, output, 0, low_level, high_level), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(ClippingHVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, static_cast<int16_t>(0));
    std::fill(output, output + ARR_LEN, static_cast<int16_t>(0));
    std::fill(ref, ref + ARR_LEN, static_cast<int16_t>(0));

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_clipping_ah(input, output, ARR_LEN, low_level, high_level), 0);

    // Integer clipping is exact - no rounding error is expected.
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], ref[i])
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
