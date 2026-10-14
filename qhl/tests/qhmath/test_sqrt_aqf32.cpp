/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_sqrt_aqf32.cpp
 @brief     Accuracy test for qhmath_hvx_sqrt_aqf32(vector) function
 =============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
#include <cmath>
#if (RUN_ON_HVX==1)
    #include "qhmath_hvx.h"
#else
typedef uint32_t qf32_t;
#endif

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_sqrt_aqf32(qf32_t *input, qf32_t *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_sqrt_aqf32(input, output, size);
#else
    return 0;
#endif
}

int32_t qhl_aqf32_convert_asf(float *input, qf32_t *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_aqf32_convert_asf(input, output, size);
#else
    return 0;
#endif
}

int32_t qhl_asf_convert_aqf32(qf32_t *input, float *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_asf_convert_aqf32(input, output, size);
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

// Only positive ranges (sqrt domain)
/*
static const range_t ranges[] = {
    {1.0e-38f, 1.175494351e-38f},
    {1.0e-37f, 2.0e-37f}, {1.0e-35f, 2.0e-35f}, {1.0e-30f, 2.0e-30f},
    {1.0e-25f, 2.0e-25f}, {1.0e-20f, 2.0e-20f}, {1.0e-15f, 2.0e-15f},
    {1.0e-10f, 2.0e-10f}, {1.0e-05f, 2.0e-05f}, {1.0e-01f, 2.0e-01f},
    {1.0e-00f, 2.0e-00f}, {1.0e+05f, 2.0e+05f}, {1.0e+10f, 2.0e+10f},
    {1.0e+15f, 2.0e+15f}, {1.0e+20f, 2.0e+20f}, {1.0e+25f, 2.0e+25f},
    {1.0e+30f, 2.0e+30f}, {1.0e+35f, 2.0e+35f}, {1.0e+37f, 2.0e+37f},
    {2.0e+38f, 2.55211754908e+38f},
};
*/

// sqrt domain is x >= 0; sqrtf of a negative value is NaN and can never compare equal.
static const range_t ranges[] = {
  {0.0f, 1000.0f}
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// global test arrays
static qf32_t input[ARR_LEN] __attribute__((aligned(128)));
static qf32_t output[ARR_LEN] __attribute__((aligned(128)));
static float input_f[ARR_LEN] __attribute__((aligned(128)));
static float ref_f[ARR_LEN] __attribute__((aligned(128)));
static float output_f[ARR_LEN] __attribute__((aligned(128)));
// The qf32 <-> sf conversion kernels require 128-byte aligned buffers.
static qf32_t input_qf32[ARR_LEN] __attribute__((aligned(128)));
static qf32_t output_qf32[ARR_LEN] __attribute__((aligned(128)));

// Random float input generator
static void fill_random_input(float *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];
        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

// Reference output generator
static void generate_ref_output(const float *in,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = sqrtf(in[i]);
    }
}

// Convert IEEE float <-> qf32 using the real HVX conversion kernels
// (qf32_t is Qualcomm's internal quantized-float encoding; a plain numeric
// cast between float and qf32_t is meaningless and produces garbage values).

static void convert_float_to_qf32(float *in,
                                  qf32_t *out,
                                  size_t len) {
    qhl_aqf32_convert_asf(in, out, static_cast<uint32_t>(len));
}

static void convert_qf32_to_float(qf32_t *in,
                                  float *out,
                                  size_t len) {
    qhl_asf_convert_aqf32(in, out, static_cast<uint32_t>(len));
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(SqrtAQF32_HVXTest, InvalidInputs) {
    EXPECT_EQ(qhl_sqrt_aqf32(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_sqrt_aqf32(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_sqrt_aqf32(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_sqrt_aqf32(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(SqrtAQF32_HVXTest, ValidInputs) {
    std::fill(input_f, input_f + ARR_LEN, 0.0f);
    std::fill(ref_f, ref_f + ARR_LEN, 0.0f);
    std::fill(output_f, output_f + ARR_LEN, 0.0f);
    std::fill(input_qf32, input_qf32 + ARR_LEN, (qf32_t)0);
    std::fill(output_qf32, output_qf32 + ARR_LEN, (qf32_t)0);

    fill_random_input(input_f, ARR_LEN);
    generate_ref_output(input_f, ref_f, ARR_LEN);

    convert_float_to_qf32(input_f, input_qf32, ARR_LEN);

    EXPECT_EQ(qhl_sqrt_aqf32(input_qf32, output_qf32, ARR_LEN), 0);

    convert_qf32_to_float(output_qf32, output_f, ARR_LEN);

    const float tolerance = 0.001f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        float ref = ref_f[i];
        float err = fabs(output_f[i] - ref);

        // relative error (matches reference style)
        //float rel_err = (ref != 0.0f) ? (err / ref) * 100.0f : err;

        EXPECT_LE(fabs(err), tolerance)
            << "Index " << i
            << " Input " << input_f[i]
            << " Output " << output_f[i]
            << " Ref " << ref;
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
    std::cout << "No scalar kernel supported for qhl_sqrt_aqf32\n";
    return 0;
#endif
}
