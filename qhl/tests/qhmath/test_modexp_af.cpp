/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_modexp_af.cpp

@brief
    Accuracy test for qhmath_hvx_modexp_af (vector) and
                qhmath_modexp_af (scalar) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <iostream>

#if RUN_ON_HVX == 1
#include "qhmath_hvx.h"
#else
#include "qhmath.h"
#endif

static int32_t qhl_modexp_af(float *input, float *output, uint32_t size, int32_t k) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_modexp_af(input, output, size, k);
#else
    return qhmath_modexp_af(input, output, size, k);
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

// modexp input ranges and exponent (k) values (from reference)
#if (RUN_ON_HVX == 1)
static const range_t ranges[] = {
    { -1000.0f, -100.0f },
    { -100.0f,   100.0f },
    {  100.0f,  1000.0f }
};

// Original k values exercised by the HVX legacy test
static const int32_t k_vals[] = { -25, 25 };
#else
// Original scalar legacy test used a very wide magnitude range for
// random members (fixed sample values were dropped in favor of the
// range-driven generator used by the shared test template).
static const range_t ranges[] = {
    { -9.99e20f, 9.99e20f }
};

// Original exponent values exercised by the scalar legacy test
static const int32_t k_vals[] = { -25, -5, -1, 0, 1, 5, 25 };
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
static const size_t K_CNT     = sizeof(k_vals) / sizeof(k_vals[0]);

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

// modexp replaces the IEEE-754 exponent field of each input element with
// (k + 127), preserving the original sign and mantissa bits.
static float modexp_ref_element(float in, int32_t k) {
    typedef union {
        float value;
        struct {
            uint32_t mantissa : 23;
            uint32_t exponent : 8;
            uint32_t sign : 1;
        } bits;
    } fp_ieee754_t;

    fp_ieee754_t x;
    x.value = in;
    x.bits.exponent = static_cast<uint32_t>(k + 0x7F);
    return x.value;
}

// Reference output generator
static void generate_ref_output(const float *in,
                                float *out,
                                size_t len,
                                int32_t k) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = modexp_ref_element(in[i], k);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(ModExpHVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_modexp_af(nullptr, output, ARR_LEN, k_vals[0]), -1);
    EXPECT_EQ(qhl_modexp_af(input, nullptr, ARR_LEN, k_vals[0]), -1);
    EXPECT_EQ(qhl_modexp_af(nullptr, nullptr, ARR_LEN, k_vals[0]), -1);
    EXPECT_EQ(qhl_modexp_af(input, output, 0, k_vals[0]), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(ModExpHVXTest, ValidInputs) {
    fill_random_input(input, ARR_LEN);

    for (size_t ki = 0; ki < K_CNT; ++ki) {
        const int32_t k = k_vals[ki];

        std::fill(output, output + ARR_LEN, 0.0f);
        std::fill(ref, ref + ARR_LEN, 0.0f);

        generate_ref_output(input, ref, ARR_LEN, k);

        EXPECT_EQ(qhl_modexp_af(input, output, ARR_LEN, k), 0)
            << "k = " << k;

        // modexp is a bit-exact exponent substitution; no numerical
        // tolerance is applicable (matches the legacy tests, which used
        // exact equality on both build variants).
        for (size_t i = 0; i < ARR_LEN; ++i) {
            EXPECT_EQ(output[i], ref[i])
                << "Index " << i
                << " Input " << input[i]
                << " k " << k;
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
