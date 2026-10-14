/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_exp2_af.cpp

@brief
    Accuracy test for qhmath_hvx_exp2_af (vector) and
                qhmath_exp2_af (scalar) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <iostream>

#if RUN_ON_HVX == 1
#include "qhmath_hvx.h"
#endif
#include "qhmath.h"

static int32_t qhl_exp2_af(float *input, float *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_exp2_af(input, output, size);
#else
    return qhmath_exp2_af(input, output, size);
#endif
}

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_t {
    float lo;
    float hi;
};

// exp2 input ranges (from legacy reference tests)
static const range_t ranges[] = {
#if (RUN_ON_HVX == 1)
    { -10.0f, -5.0f },
    {  -5.0f,  0.0f },
    {   0.0f,  5.0f },
    {   5.0f, 10.0f }
#else
    { -200.0f, -38.5f },
    {  -38.5f,   0.0f },
    {    0.0f,  38.5f },
    {   38.5f, 200.0f }
#endif
};

#if (RUN_ON_HVX == 1)
static float input[ARR_LEN] __attribute__((aligned(128)));
static float output[ARR_LEN] __attribute__((aligned(128)));
static float ref[ARR_LEN];
#else
static float_a8_t input[ARR_LEN];
static float_a8_t output[ARR_LEN];
static float_a8_t ref[ARR_LEN];
#endif

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Random input generator
static void fill_random_input(float *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];
        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

// Reference output generator (uses the scalar qhmath_exp2_f, matching the
// legacy reference generation for both build variants)
static void generate_ref_output(const float *in,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = (float)exp2f(in[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(Exp2HVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_exp2_af(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_exp2_af(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_exp2_af(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_exp2_af(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(Exp2HVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_exp2_af(input, output, ARR_LEN), 0);

#if (RUN_ON_HVX == 1)
    // Absolute tolerance carried over from the legacy HVX reference test.
    const float tolerance = 1.0f;
#else
    // Tight tolerance for the scalar reference comparison.
    const float tolerance = 1e-5f;
#endif

    for (size_t i = 0; i < ARR_LEN; ++i) {
        // exp2(x) can legitimately overflow to +/-Inf for large |x| on both
        // the reference and the output (input ranges above reach values that
        // overflow float range). Guard against an Inf-Inf subtraction, which
        // would otherwise produce NaN and fail EXPECT_NEAR spuriously.
        if (std::isinf(ref[i])) {
            EXPECT_TRUE(std::isinf(output[i]) &&
                        (std::signbit(ref[i]) == std::signbit(output[i])))
                << "Index " << i
                << " Input " << input[i]
                << " Expected " << ref[i];
        } else {
            EXPECT_NEAR(output[i], ref[i], tolerance)
                << "Index " << i
                << " Input " << input[i];
        }
    }
}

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
    return RUN_ALL_TESTS();
#endif
}
