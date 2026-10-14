/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_ahf_convert_soft_asf.cpp
 @brief     Accuracy test for qhmath_hvx_ahf_convert_soft_asf(vector) function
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
#endif

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_ahf_convert_soft_asf(float *x, __fp16 *y, uint32_t n)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_ahf_convert_soft_asf(x, y, n);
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

// fp16 valid float range
static const range_t ranges[] = {
    { -65504.0f, 65504.0f }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// global test arrays
static float input[ARR_LEN] __attribute__((aligned(128)));
static __fp16 output[ARR_LEN] __attribute__((aligned(128)));
static __fp16 ref[ARR_LEN] __attribute__((aligned(128)));

// Random input generator (float)
static void fill_random_input(float *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];
        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

// Reference output generator (float → fp16)
static void generate_ref_output(const float *in,
                                __fp16 *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = static_cast<__fp16>(in[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(AHFConvertSoftASF_HVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_ahf_convert_soft_asf(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_ahf_convert_soft_asf(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_ahf_convert_soft_asf(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_ahf_convert_soft_asf(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(AHFConvertSoftASF_HVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, (__fp16)0);
    std::fill(ref, ref + ARR_LEN, (__fp16)0);

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_ahf_convert_soft_asf(input, output, ARR_LEN), 0);

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], ref[i])
            << "Index " << i
            << " Input " << input[i];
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
    std::cout << "No scalar kernel supported for qhl_ahf_convert_soft_asf\n";
    return 0;
#endif
}
