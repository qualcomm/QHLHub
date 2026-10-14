/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_aqf32_convert_asf.cpp
 @brief     Accuracy test for qhmath_hvx_aqf32_convert_asf(vector) function
 =============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
#include <cmath>

#include "hexagon_protos.h"
#include "hexagon_types.h"
#if (RUN_ON_HVX==1)
    #include "qhmath_hvx.h"
    #include "qhmath_hvx_cvt.h"
#else
typedef uint32_t qf32_t;
#endif

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

#define PAD 64

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_aqf32_convert_asf(float *x, qf32_t *qy, uint32_t n)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_aqf32_convert_asf(x, qy, n);
#else
    return 0;
#endif
}

int32_t qhl_asf_convert_aqf32(qf32_t *x, float *qy, uint32_t n)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_asf_convert_aqf32(x, qy, n);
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
    { -1000.0f, 1000.0f }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

/* -------------------------------------------------------------------------- */

// global test arrays
static float input[ARR_LEN + PAD] __attribute__((aligned(128)));
static qf32_t output[ARR_LEN + PAD] __attribute__((aligned(128)));
static qf32_t qf32_buf[ARR_LEN + PAD] __attribute__((aligned(128)));
static float back[ARR_LEN + PAD] __attribute__((aligned(128)));

// FIX: RAND_MAX cast
static void fill_random_input(float *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */

TEST(AQF32ConvertASF_HVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_aqf32_convert_asf(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf32_convert_asf(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf32_convert_asf(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf32_convert_asf(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */

TEST(AQF32ConvertASF_HVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN + PAD, 0.0f);
    std::fill(qf32_buf, qf32_buf + ARR_LEN + PAD, (qf32_t)0);
    std::fill(back, back + ARR_LEN + PAD, 0.0f);

    fill_random_input(input, ARR_LEN);

    // forward: float → qf32
    EXPECT_EQ(qhl_aqf32_convert_asf(input, qf32_buf, ARR_LEN), 0);

    // inverse: qf32 → float
    EXPECT_EQ(qhl_asf_convert_aqf32(qf32_buf, back, ARR_LEN), 0);

    // compare in float domain
    const float tolerance = 0.05f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(back[i], input[i], tolerance)
            << "Index " << i
            << " Input " << input[i]
            << " Output " << back[i];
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
    std::cout << "No scalar kernel supported for qhl_aqf32_convert_asf\n";
    return 0;
#endif
}
