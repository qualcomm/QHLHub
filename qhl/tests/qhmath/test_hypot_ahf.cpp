/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_hypot_ahf.cpp
 @brief     Accuracy test for qhmath_hvx_hypot_ahf(vector) function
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

int32_t qhl_hypot_ahf(__fp16 *input_a, __fp16 *input_b, __fp16 *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_hypot_ahf(input_a, input_b, output, size);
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
    { -10.0f, -1.0f },
    {  -1.0f,  1.0f },
    {   1.0f, 10.0f }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

// global test arrays
static __fp16 input_a[ARR_LEN];
static __fp16 input_b[ARR_LEN];
static __fp16 output[ARR_LEN];
static __fp16 ref[ARR_LEN];

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Random input generators for half-float arrays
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
static void generate_ref_output(const __fp16 *a,
                                const __fp16 *b,
                                __fp16 *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        float af = static_cast<float>(a[i]);
        float bf = static_cast<float>(b[i]);

        out[i] = (__fp16)sqrtf(af * af + bf * bf);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(HypotHVXTest, InvalidInputs) {
    fill_random_input(input_a, ARR_LEN);
    fill_random_input(input_b, ARR_LEN);

    EXPECT_EQ(qhl_hypot_ahf(nullptr, input_b, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_hypot_ahf(input_a, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_hypot_ahf(input_a, input_b, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_hypot_ahf(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_hypot_ahf(input_a, input_b, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(HypotHVXTest, ValidInputs) {
    std::fill(input_a, input_a + ARR_LEN, (__fp16)0.0f);
    std::fill(input_b, input_b + ARR_LEN, (__fp16)0.0f);
    std::fill(output, output + ARR_LEN, (__fp16)0.0f);
    std::fill(ref, ref + ARR_LEN, (__fp16)0.0f);

    fill_random_input(input_a, ARR_LEN);
    fill_random_input(input_b, ARR_LEN);

    generate_ref_output(input_a, input_b, ref, ARR_LEN);

    EXPECT_EQ(qhl_hypot_ahf(input_a, input_b, output, ARR_LEN), 0);

    const float tolerance = 0.2f; // matches reference

    for (size_t i = 0; i < ARR_LEN; ++i) {
        float error = fabsf(static_cast<float>(ref[i]) -
                            static_cast<float>(output[i]));

        EXPECT_LE(error, tolerance)
            << "Index " << i
            << " InputA " << static_cast<float>(input_a[i])
            << " InputB " << static_cast<float>(input_b[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
  #if __HEXAGON_ARCH__ >= 68 //&& __HEXAGON_ARCH__ < 79
    return RUN_ALL_TESTS();
  #else
    std::cout << "HVX float not supported for this architecture\n";
    return 0;
  #endif
#else
    std::cout << "No scalar kernel supported for qhl_hypot_ahf\n";
    return 0;
#endif
}
