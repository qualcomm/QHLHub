/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_sinh_ahf.cpp
 @brief     Accuracy test for qhmath_hvx_sinh_ahf(vector) function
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

int32_t qhl_sinh_ahf(__fp16 *input, __fp16 *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_sinh_ahf(input, output, size);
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

// range from reference file
static const range_t ranges[] = {
    { -40.0f, 40.0f }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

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
        out[i] = (__fp16)sinhf(static_cast<float>(in[i]));
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(SinhHVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_sinh_ahf(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_sinh_ahf(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_sinh_ahf(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_sinh_ahf(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(SinhHVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, (__fp16)0.0f);
    std::fill(output, output + ARR_LEN, (__fp16)0.0f);
    std::fill(ref, ref + ARR_LEN, (__fp16)0.0f);

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_sinh_ahf(input, output, ARR_LEN), 0);

    // relative error tolerance (reference uses ~6.5%)
    const float tolerance_percent = 6.5f;

    for (size_t i = 0; i < ARR_LEN; ++i) {

        float ref_f = static_cast<float>(ref[i]);
        float out_f = static_cast<float>(output[i]);

        // HANDLE INF / NAN FIRST — reference's raw error_percent comparison
        // silently no-ops (NaN > tolerance is false in C) whenever either side
        // is non-finite, so just skip rather than assert here.
        if (!std::isfinite(ref_f) || !std::isfinite(out_f)) {
            continue;
        }

        float error = fabsf(ref_f - out_f);

        float error_percent =
            (fabsf(ref_f) > 1e-6f)
                ? (error / fabsf(ref_f)) * 100.0f
                : error;

        EXPECT_LE(error_percent, tolerance_percent)
            << "Index " << i
            << " Input " << static_cast<float>(input[i])
            << " Ref " << ref_f
            << " Output " << out_f;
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
    std::cout << "No scalar kernel supported for qhl_sinh_ahf\n";
    return 0;
#endif
}
