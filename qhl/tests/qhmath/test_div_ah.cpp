/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_div_ah.cpp
 @brief     Accuracy test for qhmath_hvx_div_ah(vector) function
 =============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <algorithm>
#if (RUN_ON_HVX==1)
    #include "qhmath_hvx.h"
#else
    typedef int16_t qhl_q8_t;
#endif

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_div_ah(int16_t *input_num, int16_t *input_den, qhl_q8_t *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_div_ah(input_num, input_den, output, size);
#else
    return 0;
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_t {
    int16_t lo;
    int16_t hi;
};

// full int16 range
static const range_t ranges[] = {
    { INT16_MIN, INT16_MAX }
};

// Q-format scaling
static const float QFORMAT_IN  = 32768.0f; // Q15
static const float QFORMAT_OUT = 256.0f;   // Q8

// global test arrays
static int16_t input1[ARR_LEN];
static int16_t input2[ARR_LEN];
static int16_t output[ARR_LEN];
static int16_t ref[ARR_LEN];

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Random input generator
static void fill_random_input(int16_t *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        int32_t rnd = rand();
        int32_t val = ranges[0].lo + (rnd % (ranges[0].hi - ranges[0].lo + 1));

        arr[i] = static_cast<int16_t>(val);
    }
}

// Reference output generator
static void generate_ref_output(const int16_t *a,
                                const int16_t *b,
                                int16_t *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        float numerator   = static_cast<float>(a[i]) / QFORMAT_IN;
        float denominator = static_cast<float>(b[i]) / QFORMAT_IN;

        if (b[i] != 0) {
            float q = numerator / denominator;
            out[i] = static_cast<int16_t>(q * QFORMAT_OUT);
        } else {
            // division by zero behavior from reference
            out[i] = static_cast<int16_t>(0x7fff);
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(DivHVX_Int16_Test, InvalidInputs) {
    fill_random_input(input1, ARR_LEN);
    fill_random_input(input2, ARR_LEN);

    EXPECT_EQ(qhl_div_ah(nullptr, input2, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_ah(input1, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_ah(input1, input2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_ah(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_ah(input1, input2, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(DivHVX_Int16_Test, ValidInputs) {
    std::fill(input1, input1 + ARR_LEN, 0);
    std::fill(input2, input2 + ARR_LEN, 0);
    std::fill(output, output + ARR_LEN, 0);
    std::fill(ref, ref + ARR_LEN, 0);

    fill_random_input(input1, ARR_LEN);
    fill_random_input(input2, ARR_LEN);

    generate_ref_output(input1, input2, ref, ARR_LEN);

    EXPECT_EQ(qhl_div_ah(input1, input2, output, ARR_LEN), 0);

    const int16_t tolerance = 32; // matches reference

    for (size_t i = 0; i < ARR_LEN; ++i) {
        int16_t error = ref[i] - output[i];
        if (error < 0) error = -error;

        EXPECT_LE(error, tolerance)
            << "Index " << i
            << " Numerator " << input1[i]
            << " Denominator " << input2[i]
            << " Ref " << ref[i]
            << " Output " << output[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_div_ah\n";
    return 0;
#endif
}
