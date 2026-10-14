/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_clipping_ahf.cpp
 @brief     Accuracy test for qhmath_hvx_clipping_ahf(vector) function
 =============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#if (RUN_ON_HVX==1)
    #include "qhmath_hvx.h"
#endif

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_clipping_ahf(__fp16 *input, __fp16 *output, uint32_t size, __fp16 *low_level, __fp16 *high_level)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_clipping_ahf(input, output, size, low_level, high_level);
#else
    return 0;
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_t {
    float lo;
    float hi;
};

// ranges from reference file
static const range_t ranges[] = {
    { -1000.0f, -100.0f },
    { -100.0f,   100.0f },
    {  100.0f,  1000.0f }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

// clipping bounds (from reference)
static __fp16 low_level  = (__fp16)-110.0f;
static __fp16 high_level = (__fp16) 110.0f;

// global test arrays
static __fp16 input[ARR_LEN];
static __fp16 output[ARR_LEN];
static __fp16 ref[ARR_LEN];

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Random input generator
static void fill_random_input(__fp16 *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];

        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);

        float val = r.lo + rnd * (r.hi - r.lo);

        arr[i] = (__fp16)val;
    }
}

// Reference output generator
static void generate_ref_output(const __fp16 *in,
                                __fp16 *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        __fp16 val = in[i];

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

    EXPECT_EQ(qhl_clipping_ahf(nullptr, output, ARR_LEN, &low_level, &high_level), -1);
    EXPECT_EQ(qhl_clipping_ahf(input, nullptr, ARR_LEN, &low_level, &high_level), -1);
    EXPECT_EQ(qhl_clipping_ahf(nullptr, nullptr, ARR_LEN, &low_level, &high_level), -1);
    EXPECT_EQ(qhl_clipping_ahf(input, output, 0, &low_level, &high_level), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(ClippingHVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, (__fp16)0.0f);
    std::fill(output, output + ARR_LEN, (__fp16)0.0f);
    std::fill(ref, ref + ARR_LEN, (__fp16)0.0f);

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_clipping_ahf(input, output, ARR_LEN,
                                     &low_level, &high_level), 0);

    // exact comparison expected
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_FLOAT_EQ(static_cast<float>(output[i]),
                        static_cast<float>(ref[i]))
            << "Index " << i
            << " Input " << static_cast<float>(input[i])
            << " Low "   << static_cast<float>(low_level)
            << " High "  << static_cast<float>(high_level);
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
  #if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79
    return RUN_ALL_TESTS();
  #else
    std::cout << "HVX float not supported for this architecture\n";
    return 0;
  #endif
#else
    std::cout << "No scalar kernel supported for qhl_clipping_ahf\n";
    return 0;
#endif
}
