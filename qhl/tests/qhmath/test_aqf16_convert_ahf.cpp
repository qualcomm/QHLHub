/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_aqf16_convert_ahf.cpp
 @brief     Accuracy test for qhmath_hvx_aqf16_convert_ahf(vector) function
 =============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include "hexagon_protos.h"
#include "hexagon_types.h"
#if (RUN_ON_HVX==1)
    #include "qhmath_hvx.h"
    #include "qhmath_hvx_cvt.h"
#else
typedef uint16_t qf16_t;
#endif

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_aqf16_convert_ahf(__fp16 *x, qf16_t *qy, uint32_t npoints)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_aqf16_convert_ahf(x, qy, npoints);
#else
    return 0;
#endif
}

int32_t qhl_ahf_convert_aqf16(qf16_t *x, __fp16 *qy, uint32_t npoints)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_ahf_convert_aqf16(x, qy, npoints);
#else
    return 0;
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper data                                                                */
/* -------------------------------------------------------------------------- */

// Using half-float type
typedef __fp16 hfloat;

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// global test arrays
// The qf16 <-> hf conversion kernels require 128-byte aligned buffers.
static hfloat input[ARR_LEN] __attribute__((aligned(128)));
static qf16_t output[ARR_LEN] __attribute__((aligned(128)));
static hfloat ref[ARR_LEN] __attribute__((aligned(128)));
static qf16_t output_qf[ARR_LEN] __attribute__((aligned(128)));
static hfloat output_back[ARR_LEN] __attribute__((aligned(128)));
static qf16_t temp[ARR_LEN] __attribute__((aligned(128)));

// Random input generator (half-float)
static void fill_random_input(hfloat *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);

        // Spread values in a reasonable range
        float val = -1000.0f + rnd * 2000.0f;

        arr[i] = static_cast<hfloat>(val);
    }
}

// Reference conversion: round-trip check (ahf -> aqf16 -> ahf)
static void generate_ref_output(hfloat *in,
                                hfloat *out,
                                size_t len) {
    // forward conversion
    qhl_aqf16_convert_ahf(in, temp, len);

    // backward conversion
    qhl_ahf_convert_aqf16(temp, out, len);
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(Aqf16ConvertAHFTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_aqf16_convert_ahf(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf16_convert_ahf(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf16_convert_ahf(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf16_convert_ahf(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(Aqf16ConvertAHFTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, (hfloat)0.0f);
    std::fill(ref, ref + ARR_LEN, (hfloat)0.0f);
    std::fill(output_qf, output_qf + ARR_LEN, (qf16_t)0);
    std::fill(output_back, output_back + ARR_LEN, (hfloat)0.0f);

    fill_random_input(input, ARR_LEN);

    // reference via round-trip
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_aqf16_convert_ahf(input, output_qf, ARR_LEN), 0);
    EXPECT_EQ(qhl_ahf_convert_aqf16(output_qf, output_back, ARR_LEN), 0);

    // tolerance: conversion may lose precision
    const float tolerance = 1.0f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(static_cast<float>(output_back[i]),
                    static_cast<float>(ref[i]),
                    tolerance)
            << "Index " << i
            << " Input " << static_cast<float>(input[i]);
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
    std::cout << "No scalar kernel supported for qhl_aqf16_convert_ahf\n";
    return 0;
#endif
}
