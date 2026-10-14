/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_exp_ahf.cpp
 @brief     Accuracy test for qhmath_hvx_exp_ahf(vector) function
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

int32_t qhl_exp_ahf(__fp16 *restrict input, __fp16 *restrict output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_exp_ahf(input, output, size);
#else
    return 0;
#endif
}

/* -------------------------------------------------------------------------- */

struct range_t {
    float lo;
    float hi;
};

// FIXED RANGE (avoid overflow)
static const range_t ranges[] = {
    { 0.0f, 20.0f }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

// global test arrays
static __fp16 input[ARR_LEN];
static __fp16 output[ARR_LEN];
static __fp16 ref[ARR_LEN];

/* -------------------------------------------------------------------------- */

static void fill_random_input(__fp16 *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];

        float rnd = (float)rand() / (float)RAND_MAX;
        float val = r.lo + rnd * (r.hi - r.lo);

        arr[i] = (__fp16)val;
    }
}

/* -------------------------------------------------------------------------- */

static void generate_ref_output(const __fp16 *in,
                                __fp16 *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        float ref_val = expf((float)in[i]);
        out[i] = (__fp16)ref_val;
    }
}

/* -------------------------------------------------------------------------- */

TEST(ExpHVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_exp_ahf(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_exp_ahf(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_exp_ahf(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_exp_ahf(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */

TEST(ExpHVXTest, ValidInputs) {
    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_exp_ahf(input, output, ARR_LEN), 0);

    const float tolerance_percent = 3.0f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        float ref_f = (float)ref[i];
        float out_f = (float)output[i];

        // FIX: INF handling
        if (!std::isfinite(ref_f) || !std::isfinite(out_f)) {
            EXPECT_TRUE(std::isinf(ref_f) && std::isinf(out_f))
                << "Index " << i
                << " Input " << (float)input[i];
            continue;
        }

        float error = fabsf(ref_f - out_f);

        float error_percent = (fabsf(ref_f) > 1e-6f)
                                ? (error / fabsf(ref_f)) * 100.0f
                                : error;

        EXPECT_LE(error_percent, tolerance_percent)
            << "Index " << i
            << " Input " << (float)input[i]
            << " Ref " << ref_f
            << " Output " << out_f;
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
    std::cout << "No scalar kernel supported for qhl_exp_ahf\n";
    return 0;
#endif
}
