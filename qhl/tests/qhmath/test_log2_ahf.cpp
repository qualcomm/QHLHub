/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_log2_ahf.cpp
 @brief     Accuracy test for qhmath_hvx_log2_ahf(vector) function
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

int32_t qhl_log2_ahf(__fp16 *restrict input, __fp16 *restrict output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_log2_ahf(input, output, size);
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

// ranges from reference file (strictly positive domain)
static const range_t ranges[] = {
    {    0.0f,     5.0f },
    {    5.0f,    10.0f },
    {   10.0f,   100.0f },
    {  100.0f,  1000.0f },
    { 1000.0f, 10000.0f }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

// global test arrays
static __fp16 input[ARR_LEN];
static __fp16 output[ARR_LEN];
static __fp16 ref[ARR_LEN];

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Random input generator (half-float)
static void fill_random_input(__fp16 *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];

        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);

        float val = r.lo + rnd * (r.hi - r.lo);

        // avoid log domain issue
        if (val <= 0.0f) {
            val = 1e-3f;
        }

        arr[i] = (__fp16)val;
    }
}

// Reference output generator
static void generate_ref_output(const __fp16 *in,
                                __fp16 *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = (__fp16)log2f(static_cast<float>(in[i]));
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(Log2HVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_log2_ahf(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_log2_ahf(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_log2_ahf(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_log2_ahf(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(Log2HVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, (__fp16)0.0f);
    std::fill(output, output + ARR_LEN, (__fp16)0.0f);
    std::fill(ref, ref + ARR_LEN, (__fp16)0.0f);

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_log2_ahf(input, output, ARR_LEN), 0);

    const float tolerance = 8.0f; // matches reference

    for (size_t i = 0; i < ARR_LEN; ++i) {
        float error = fabsf(static_cast<float>(ref[i]) -
                            static_cast<float>(output[i]));

        EXPECT_LE(error, tolerance)
            << "Index " << i
            << " Input " << static_cast<float>(input[i])
            << " Ref " << static_cast<float>(ref[i])
            << " Output " << static_cast<float>(output[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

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
    std::cout << "No scalar kernel supported for qhl_log2_ahf\n";
    return 0;
#endif
}
