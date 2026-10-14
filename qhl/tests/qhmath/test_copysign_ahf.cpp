/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_copysign_ahf.cpp
 @brief     Accuracy test for qhmath_hvx_copysign_ahf(vector) function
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

int32_t qhl_copysign_ahf(__fp16 *input, __fp16 *y, __fp16 *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_copysign_ahf(input, y, output, size);
#else
    return 0;
#endif
}

struct range_t {
    float lo;
    float hi;
};

static const range_t ranges[] = {
    { -1000.0f, -100.0f },
    { -100.0f,   100.0f },
    {  100.0f,  1000.0f }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

static const __fp16 y_values[] = { (__fp16)-1.0f, (__fp16)1.0f };
static const size_t Y_CNT = sizeof(y_values) / sizeof(y_values[0]);

// global test arrays
static __fp16 input[ARR_LEN]  __attribute__((aligned(128)));
static __fp16 output[ARR_LEN] __attribute__((aligned(128)));
static __fp16 ref[ARR_LEN]    __attribute__((aligned(128)));

/* -------------------------------------------------------------------------- */

static void fill_random_input(__fp16 *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];

        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);

        arr[i] = (__fp16)(r.lo + rnd * (r.hi - r.lo));
    }
}

/* reference */
static void generate_ref_output(const __fp16 *in,
                                __fp16 *out,
                                size_t len,
                                float y)
{
    for (size_t i = 0; i < len; ++i) {
        float in_f = static_cast<float>(in[i]);
        float abs_val = fabsf(in_f);
        float result = (y < 0.0f) ? -abs_val : abs_val;

        out[i] = (__fp16)result;
    }
}

/* -------------------------------------------------------------------------- */

TEST(CopySignHVXTest, InvalidInputs) {
    __fp16 y = y_values[0];

    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_copysign_ahf(nullptr, &y, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_copysign_ahf(input, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_copysign_ahf(input, &y, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_copysign_ahf(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_copysign_ahf(input, &y, output, 0), -1);
}

/* -------------------------------------------------------------------------- */

TEST(CopySignHVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN, (__fp16)0.0f);
    std::fill(output, output + ARR_LEN, (__fp16)0.0f);
    std::fill(ref, ref + ARR_LEN, (__fp16)0.0f);

    fill_random_input(input, ARR_LEN);

    for (size_t k = 0; k < Y_CNT; ++k) {
        float y = static_cast<float>(y_values[k]);

        generate_ref_output(input, ref, ARR_LEN, y);

        __fp16 y_val = y_values[k];   // FIX: non-const copy

        EXPECT_EQ(qhl_copysign_ahf(input, &y_val, output, ARR_LEN), 0);

        for (size_t i = 0; i < ARR_LEN; ++i) {
            EXPECT_FLOAT_EQ(static_cast<float>(output[i]),
                            static_cast<float>(ref[i]))
                << "Index " << i
                << " Input " << static_cast<float>(input[i])
                << " y "     << y;
        }
    }
}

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
    std::cout << "No scalar kernel supported for qhl_copysign_ahf\n";
    return 0;
#endif
}
