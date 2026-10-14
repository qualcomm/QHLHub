/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_cosh_ahf.cpp
 @brief     Accuracy test for qhmath_hvx_cosh_ahf(vector) function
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

int32_t qhl_cosh_ahf(__fp16 *input, __fp16 *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_cosh_ahf(input, output, size);
#else
    return 0;
#endif
}

/* -------------------------------------------------------------------------- */

struct range_t {
    float lo;
    float hi;
};

static const range_t ranges[] = {
    { -40.0f, 40.0f }
};

// global test arrays
static __fp16 input[ARR_LEN];
static __fp16 output[ARR_LEN];
static __fp16 ref[ARR_LEN];

/* -------------------------------------------------------------------------- */

static void fill_random_input(__fp16 *arr, size_t len) {
    float lo = ranges[0].lo;
    float hi = ranges[0].hi;
    for (size_t i = 0; i < len; ++i) {
        arr[i] = (__fp16)(lo + (hi - lo) * i / len);
    }
}

/* -------------------------------------------------------------------------- */

static void generate_ref_output(const __fp16 *in,
                                __fp16 *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = (__fp16)coshf((float)in[i]);
    }
}

/* -------------------------------------------------------------------------- */

TEST(CoshHVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_cosh_ahf(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_cosh_ahf(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_cosh_ahf(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_cosh_ahf(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */

TEST(CoshHVXTest, ValidInputs) {
    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_cosh_ahf(input, output, ARR_LEN), 0);

    const float tolerance_percent = 6.5f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        float ref_f = (float)ref[i];
        float out_f = (float)output[i];

        // FIX 1: handle INF/NaN correctly
        if (!std::isfinite(ref_f) || !std::isfinite(out_f)) {
            EXPECT_TRUE(std::isinf(ref_f) && std::isinf(out_f))
                << "Index " << i
                << " Input " << (float)input[i];
            continue;
        }

        float error = fabsf(ref_f - out_f);

        float error_percent =
            (fabsf(ref_f) > 1e-6f)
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
  #if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79
    return RUN_ALL_TESTS();
  #else
    std::cout << "HVX float not supported for this architecture\n";
    return 0;
  #endif
#else
    std::cout << "No scalar kernel supported for qhl_cosh_ahf\n";
    return 0;
#endif
}
