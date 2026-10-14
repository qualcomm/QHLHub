/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_modexp_ahf.cpp
 @brief     Accuracy test for qhmath_hvx_modexp_ahf(vector) function
 =============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <cstdint>
#if (RUN_ON_HVX==1)
    #include "qhmath_hvx.h"
#endif

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_modexp_ahf(__fp16 *input, __fp16 *output, uint32_t size, int32_t k)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_modexp_ahf(input, output, size, k);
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

// ranges from reference
static const range_t ranges[] = {
    { -1000.0f, -100.0f },
    { -100.0f,   100.0f },
    {  100.0f,  1000.0f }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

// k values from reference
static const int32_t k_vals[] = { -5, 5 };
static const size_t K_CNT = sizeof(k_vals) / sizeof(k_vals[0]);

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

// Reference output generator (bit manipulation like SDK)
static void generate_ref_output(const __fp16 *in,
                                __fp16 *out,
                                size_t len,
                                int32_t k) {
    typedef union {
        __fp16 f;
        uint16_t u;
    } fp16_union;

    for (size_t i = 0; i < len; ++i) {
        fp16_union val;
        val.f = in[i];

        // extract exponent (5 bits), bits [14:10]
        uint16_t exponent = (val.u >> 10) & 0x1F;

        // modify exponent (bias = 15)
        exponent = static_cast<uint16_t>(k + 15);

        // clear old exponent bits
        val.u &= ~(0x1F << 10);

        // set new exponent
        val.u |= (exponent & 0x1F) << 10;

        out[i] = val.f;
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(ModExpHVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    int32_t k = k_vals[0];

    EXPECT_EQ(qhl_modexp_ahf(nullptr, output, ARR_LEN, k), -1);
    EXPECT_EQ(qhl_modexp_ahf(input, nullptr, ARR_LEN, k), -1);
    EXPECT_EQ(qhl_modexp_ahf(nullptr, nullptr, ARR_LEN, k), -1);
    EXPECT_EQ(qhl_modexp_ahf(input, output, 0, k), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(ModExpHVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, (__fp16)0.0f);
    std::fill(output, output + ARR_LEN, (__fp16)0.0f);
    std::fill(ref, ref + ARR_LEN, (__fp16)0.0f);

    fill_random_input(input, ARR_LEN);

    for (size_t k_idx = 0; k_idx < K_CNT; ++k_idx) {
        int32_t k = k_vals[k_idx];

        generate_ref_output(input, ref, ARR_LEN, k);

        EXPECT_EQ(qhl_modexp_ahf(input, output, ARR_LEN, k), 0);

        // exact comparison (bit-level operation)
        for (size_t i = 0; i < ARR_LEN; ++i) {
            EXPECT_FLOAT_EQ(static_cast<float>(output[i]),
                            static_cast<float>(ref[i]))
                << "Index " << i
                << " Input " << static_cast<float>(input[i])
                << " k " << k;
        }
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
    std::cout << "No scalar kernel supported for qhl_modexp_ahf\n";
    return 0;
#endif
}
