/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_div_ahf.cpp
 @brief     Accuracy test for qhmath_hvx_div_ahf(vector) function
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

int32_t qhl_div_ahf(__fp16 *input_num, __fp16 *input_den, __fp16 *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_div_ahf(input_num, input_den, output, size);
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

// numerator ranges (from reference)
static const range_t ranges0[] = {
    { -100.0f, -1.0f },
    {  -1.0f,  -0.0f },
    {   0.0f,   1.0f },
    {   1.0f, 100.0f },
    { -50.0f,  -0.0f },
    {   0.0f,  50.0f },
    {   0.0f,   5.0f },
    {   5.0f,  20.0f }
};

// denominator ranges (from reference)
static const range_t ranges1[] = {
    { -100.0f, -1.0f },
    {  -1.0f,  -0.0f },
    {   0.0f,   1.0f },
    {   1.0f, 100.0f },
    {  50.0f,   0.0f },
    {  -0.0f, -50.0f },
    {   5.0f,  20.0f },
    {   0.0f,   5.0f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);
static const size_t RANGE_CNT1 = sizeof(ranges1) / sizeof(ranges1[0]);

// global test arrays
static __fp16 n[ARR_LEN];
static __fp16 d[ARR_LEN];
static __fp16 output[ARR_LEN];
static __fp16 ref[ARR_LEN];

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Random input generator
static void fill_random_input(__fp16 *arr,
                              size_t len,
                              const range_t *ranges,
                              size_t range_cnt,
                              bool avoid_zero = false) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % range_cnt];

        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);

        float val = r.lo + rnd * (r.hi - r.lo);

        // Avoid zero denominator if needed
        if (avoid_zero && fabsf(val) < 1e-6f) {
            val = 1e-3f;
        }

        arr[i] = (__fp16)val;
    }
}

// Reference output generator
static void generate_ref_output(const __fp16 *n,
                                const __fp16 *d,
                                __fp16 *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = (__fp16)(static_cast<float>(n[i]) /
                          static_cast<float>(d[i]));
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(DivHVXTest, InvalidInputs) {
    fill_random_input(n, ARR_LEN, ranges0, RANGE_CNT0);
    fill_random_input(d, ARR_LEN, ranges1, RANGE_CNT1, true);

    EXPECT_EQ(qhl_div_ahf(nullptr, d, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_ahf(n, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_ahf(n, d, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_ahf(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_ahf(n, d, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(DivHVXTest, ValidInputs) {
    std::fill(n, n + ARR_LEN, (__fp16)0.0f);
    std::fill(d, d + ARR_LEN, (__fp16)0.0f);
    std::fill(output, output + ARR_LEN, (__fp16)0.0f);
    std::fill(ref, ref + ARR_LEN, (__fp16)0.0f);

    fill_random_input(n, ARR_LEN, ranges0, RANGE_CNT0);
    fill_random_input(d, ARR_LEN, ranges1, RANGE_CNT1, true);

    generate_ref_output(n, d, ref, ARR_LEN);

    EXPECT_EQ(qhl_div_ahf(n, d, output, ARR_LEN), 0);

    const float tolerance = 2.0f; // matches reference

    for (size_t i = 0; i < ARR_LEN; ++i) {
        float error = fabsf(static_cast<float>(ref[i]) -
                            static_cast<float>(output[i]));

        EXPECT_LE(error, tolerance)
            << "Index " << i
            << " Numerator " << static_cast<float>(n[i])
            << " Denominator " << static_cast<float>(d[i]);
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
    std::cout << "No scalar kernel supported for qhl_div_ahf\n";
    return 0;
#endif
}
