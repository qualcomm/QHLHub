/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_inv_aqf32.cpp
 @brief     Accuracy test for qhmath_hvx_inv_aqf32(vector) function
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

int32_t qhl_inv_aqf32(qf32_t *input, qf32_t *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_inv_aqf32(input, output, size);
#else
    return 0;
#endif
}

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
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_t {
    float lo;
    float hi;
};

// Follow reference style ranges (matches test_inv_aqf32.c ranges0)
static const range_t ranges[] = {
    { -1000.0f, -100.0f },
    { -100.0f,   100.0f },
    {  100.0f,   1000.0f }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// global test arrays
// The qf32 <-> sf conversion kernels require 128-byte aligned buffers.

static float input_f[ARR_LEN] __attribute__((aligned(128)));
static float ref_f[ARR_LEN] __attribute__((aligned(128)));
static float output_f[ARR_LEN] __attribute__((aligned(128)));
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
        out[i] = 1.0f / in[i];
    }
}

// Convert IEEE float <-> qf32 using the real HVX conversion kernels
// (qf32_t is Qualcomm's internal quantized-float encoding; a plain numeric
// cast between float and qf32_t is meaningless and produces garbage values).

static void convert_float_to_qf32(const float *in,
                                  qf32_t *out,
                                  size_t len) {
    qhl_aqf32_convert_asf(const_cast<float *>(in), out, static_cast<uint32_t>(len));
}

static void convert_qf32_to_float(const qf32_t *in,
                                  float *out,
                                  size_t len) {
    qhl_asf_convert_aqf32(const_cast<qf32_t *>(in), out, static_cast<uint32_t>(len));
}


/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(InvAQF32_HVXTest, InvalidInputs) {
    EXPECT_EQ(qhl_inv_aqf32(nullptr, output_qf32, ARR_LEN), -1);
    EXPECT_EQ(qhl_inv_aqf32(input_qf32, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_inv_aqf32(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_inv_aqf32(input_qf32, output_qf32, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(InvAQF32_HVXTest, ValidInputs) {
    std::fill(input_f, input_f + ARR_LEN, 0.0f);
    std::fill(ref_f, ref_f + ARR_LEN, 0.0f);
    std::fill(output_f, output_f + ARR_LEN, 0.0f);
    std::fill(input_qf32, input_qf32 + ARR_LEN, (qf32_t)0);
    std::fill(output_qf32, output_qf32 + ARR_LEN, (qf32_t)0);

    fill_random_input(input_f, ARR_LEN);
    generate_ref_output(input_f, ref_f, ARR_LEN);

    convert_float_to_qf32(input_f, input_qf32, ARR_LEN);

    EXPECT_EQ(qhl_inv_aqf32(input_qf32, output_qf32, ARR_LEN), 0);

    convert_qf32_to_float(output_qf32, output_f, ARR_LEN);

    const float tolerance = 0.05f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(output_f[i], ref_f[i], tolerance)
            << "Index " << i
            << " Input " << input_f[i];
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
    std::cout << "No scalar kernel supported for qhl_inv_aqf32\n";
    return 0;
#endif
}
