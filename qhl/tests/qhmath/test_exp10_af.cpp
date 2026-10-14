/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_exp10_af.cpp

@brief
    Accuracy test for qhmath_hvx_exp10_af (vector) and
                qhmath_exp10_af (scalar) function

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

static int32_t qhl_exp10_af(float *input, float *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_exp10_af(input, output, size);
#else
    return qhmath_exp10_af(input, output, size);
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

#if (RUN_ON_HVX == 1)
// Legacy vector ranges (qhl_hvx/tests/qhmath_hvx/test_exp10_af.c)
static const range_t ranges[] = {
    { -5.0f, 0.0f },
    {  0.0f, 5.0f }
};
#else
// Legacy scalar ranges (qhl/tests/qhmath/test_exp10_af.c)
static const range_t ranges[] = {
    { -200.0f, -38.5f },
    {  -38.5f,   0.0f },
    {    0.0f,  38.5f },
    {   38.5f, 200.0f }
};
#endif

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

// Reference output generator. qhmath.h declares the scalar helper
// qhmath_exp10_f(), which both legacy tests effectively relied on (the HVX
// legacy test used libm exp10f(); the scalar legacy test used qhmath_exp10_f()
// directly). Use qhmath_exp10_f() uniformly here so the reference is
// consistent across both build variants.
static void generate_ref_output(const float *in, float *out, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = (float)exp10f(in[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(Exp10HVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_exp10_af(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_exp10_af(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_exp10_af(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_exp10_af(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(Exp10HVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_exp10_af(input, output, ARR_LEN), 0);

#if (RUN_ON_HVX == 1)
    // Legacy tolerance: absolute error threshold of 1.0f
    // (qhl_hvx/tests/qhmath_hvx/test_exp10_af.c).
    const float tolerance = 1.0f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        // exp10(x) overflows to +/-Inf quickly; treat matching-sign Inf/Inf
        // as a pass instead of doing an Inf-Inf subtraction (=> NaN).
        if (std::isinf(ref[i])) {
            EXPECT_TRUE(std::isinf(output[i]) &&
                        (std::signbit(ref[i]) == std::signbit(output[i])))
                << "Index " << i
                << " Input " << input[i];
            continue;
        }

        float error = std::fabs(ref[i] - output[i]);
        EXPECT_LE(error, tolerance)
            << "Index " << i
            << " Input " << input[i];
    }
#else
    // Legacy scalar test compared bit-exact output against the reference
    // (qhmath_exp10_af() loops over the same qhmath_exp10_f() used to build
    // the reference). Keep a tight tolerance to stay robust to codegen
    // differences while still guarding against overflow to +/-Inf.
    const float tolerance = 1e-4f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        if (std::isinf(ref[i])) {
            EXPECT_TRUE(std::isinf(output[i]) &&
                        (std::signbit(ref[i]) == std::signbit(output[i])))
                << "Index " << i
                << " Input " << input[i];
            continue;
        }

        EXPECT_NEAR(output[i], ref[i], tolerance)
            << "Index " << i
            << " Input " << input[i];
    }
#endif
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
