/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_div_aw.cpp
 @brief     Accuracy test for qhmath_hvx_div_aw(vector) function
 =============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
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

int32_t qhl_div_aw(int32_t *input_num, int32_t *input_den, int32_t *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_div_aw(input_num, input_den, output, size);
#else
    return 0;
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_t {
    int32_t lo;
    int32_t hi;
};

// ranges from reference
static const range_t ranges[] = {
    { -999200000, -499600000 },
    { -499600000, -249800000 },
    { -249800000, 0 },
    { 0,           249800000 },
    { 249800000,   499600000 },
    { 499600000,   999200000 }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

// Q-format scaling
static const float QFORMAT_IN  = 2147483648.0f; // 2^31
static const float QFORMAT_OUT = 65536.0f;      // 2^16

// global test arrays
static int32_t input1[ARR_LEN];
static int32_t input2[ARR_LEN];
static int32_t output[ARR_LEN];
static int32_t ref[ARR_LEN];

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Random input generator
static void fill_random_input(int32_t *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];

        int64_t rnd = rand();
        int32_t val = r.lo + (rnd % (r.hi - r.lo + 1));

        arr[i] = val;
    }
}

// Reference output generator
static void generate_ref_output(const int32_t *a,
                                const int32_t *b,
                                int32_t *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        float numerator   = static_cast<float>(a[i]) / QFORMAT_IN;
        float denominator = static_cast<float>(b[i]) / QFORMAT_IN;

        // avoid undefined behavior (even though reference doesn't explicitly guard)
        if (b[i] != 0) {
            float q = numerator / denominator;
            out[i] = static_cast<int32_t>(q * QFORMAT_OUT);
        } else {
            out[i] = 0x7fffffff; // safe saturation choice
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(DivHVX_Int32_Test, InvalidInputs) {
    fill_random_input(input1, ARR_LEN);
    fill_random_input(input2, ARR_LEN);

    EXPECT_EQ(qhl_div_aw(nullptr, input2, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_aw(input1, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_aw(input1, input2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_aw(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_div_aw(input1, input2, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(DivHVX_Int32_Test, ValidInputs) {
    std::fill(input1, input1 + ARR_LEN, 0);
    std::fill(input2, input2 + ARR_LEN, 0);
    std::fill(output, output + ARR_LEN, 0);
    std::fill(ref, ref + ARR_LEN, 0);

    fill_random_input(input1, ARR_LEN);
    fill_random_input(input2, ARR_LEN);

    generate_ref_output(input1, input2, ref, ARR_LEN);

    EXPECT_EQ(qhl_div_aw(input1, input2, output, ARR_LEN), 0);

    const int32_t tolerance = 256; // from reference

    for (size_t i = 0; i < ARR_LEN; ++i) {
        int32_t error = ref[i] - output[i];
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
    std::cout << "No scalar kernel supported for qhl_div_aw\n";
    return 0;
#endif
}
