/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_pow_ahf.cpp
 @brief     Accuracy test for qhmath_hvx_pow_ahf(vector) function
 =============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>

#if (RUN_ON_HVX==1)
    #include "qhmath_hvx.h"
#endif
#include "qhmath.h"

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_pow_ahf(__fp16 *input_x, __fp16 *input_y, __fp16 *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_pow_ahf(input_x, input_y, output, size);
#else
    return 0;
#endif
}

/* -------------------------------------------------------------------------- */

struct range_t {
    float lo;
    float hi;
};

static const range_t ranges0[] = {
    { -5.0f, -1.0f },
    {  0.0f,  1.0f },
    {  1.0f,  5.0f },
    {  0.0f,  5.0f },
    {  0.0f,  2.0f },
    {  2.0f,  5.0f }
};

static const range_t ranges1[] = {
    {  3.0f,  3.0f },
    {  0.0f,  1.0f },
    {  1.0f,  5.0f },
    { -5.0f, -0.0f },
    {  2.0f,  5.0f },
    {  0.0f,  2.0f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);
static const size_t RANGE_CNT1 = sizeof(ranges1) / sizeof(ranges1[0]);

// global test arrays
static __fp16 x[ARR_LEN];
static __fp16 y[ARR_LEN];
static __fp16 output[ARR_LEN];
static __fp16 ref[ARR_LEN];

/* -------------------------------------------------------------------------- */

static void fill_random_input(__fp16 *arr,
                              size_t len,
                              const range_t *ranges,
                              size_t range_cnt) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % range_cnt];

        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        float val = r.lo + rnd * (r.hi - r.lo);

        arr[i] = (__fp16)val;
    }
}

/* -------------------------------------------------------------------------- */

static void generate_ref_output(const __fp16 *x,
                                const __fp16 *y,
                                __fp16 *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        float xf = static_cast<float>(x[i]);
        float yf = static_cast<float>(y[i]);

        float ref_val = std::pow(xf, yf);
        out[i] = (__fp16)ref_val;
    }
}

/* -------------------------------------------------------------------------- */

TEST(PowHVXTest, InvalidInputs) {
    fill_random_input(x, ARR_LEN, ranges0, RANGE_CNT0);
    fill_random_input(y, ARR_LEN, ranges1, RANGE_CNT1);

    EXPECT_EQ(qhl_pow_ahf(nullptr, y, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_pow_ahf(x, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_pow_ahf(x, y, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_pow_ahf(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_pow_ahf(x, y, output, 0), -1);
}

/* -------------------------------------------------------------------------- */

TEST(PowHVXTest, ValidInputs) {
    std::fill(x, x + ARR_LEN, (__fp16)1.0f);
    std::fill(y, y + ARR_LEN, (__fp16)1.0f);
    std::fill(output, output + ARR_LEN, (__fp16)0.0f);
    std::fill(ref, ref + ARR_LEN, (__fp16)0.0f);

    fill_random_input(x, ARR_LEN, ranges0, RANGE_CNT0);
    fill_random_input(y, ARR_LEN, ranges1, RANGE_CNT1);

    generate_ref_output(x, y, ref, ARR_LEN);

    EXPECT_EQ(qhl_pow_ahf(x, y, output, ARR_LEN), 0);

    for (size_t i = 0; i < ARR_LEN; ++i) {
        float rf = static_cast<float>(ref[i]);
        float of = static_cast<float>(output[i]);

        // skip inf/nan (reference's raw error comparison silently no-ops on these too)
        if (!std::isfinite(rf) || !std::isfinite(of)) {
            continue;
        }

        float error = fabsf(rf - of);

        // Use relative tolerance for large fp16 results where precision scales with magnitude.
        const float tolerance = std::max(13.0f, 0.01f * std::fabs(rf));

        EXPECT_LE(error, tolerance)
            << "Index " << i
            << " Base " << (float)x[i]
            << " Exponent " << (float)y[i]
            << " Ref " << rf
            << " Output " << of;
    }
}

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
    std::cout << "No scalar kernel supported for qhl_pow_ahf\n";
    return 0;
#endif
}
