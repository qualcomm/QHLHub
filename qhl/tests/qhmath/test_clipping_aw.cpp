/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_clipping_aw.cpp
 @brief     Accuracy test for qhmath_hvx_clipping_aw(vector) function
 =============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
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

int32_t qhl_clipping_aw(int32_t *input, int32_t *output, uint32_t size, int32_t low_level, int32_t high_level)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_clipping_aw(input, output, size, low_level, high_level);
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
    { -200000, -10000 },
    {  -10000,  -1000 },
    {   -1000,   1000 },
    {    1000,  10000 },
    {   10000, 200000 }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

// clipping bounds
static const int32_t low_level  = -1010;
static const int32_t high_level =  1010;

// global test arrays
static int32_t input[ARR_LEN];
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
static void generate_ref_output(const int32_t *in,
                                int32_t *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        int32_t val = in[i];

        if (val < low_level) {
            val = low_level;
        } else if (val > high_level) {
            val = high_level;
        }

        out[i] = val;
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(ClippingHVX_Int32_Test, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_clipping_aw(nullptr, output, ARR_LEN, low_level, high_level), -1);
    EXPECT_EQ(qhl_clipping_aw(input, nullptr, ARR_LEN, low_level, high_level), -1);
    EXPECT_EQ(qhl_clipping_aw(nullptr, nullptr, ARR_LEN, low_level, high_level), -1);
    EXPECT_EQ(qhl_clipping_aw(input, output, 0, low_level, high_level), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(ClippingHVX_Int32_Test, ValidInputs) {
    std::fill(input, input + ARR_LEN, 0);
    std::fill(output, output + ARR_LEN, 0);
    std::fill(ref, ref + ARR_LEN, 0);

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_clipping_aw(input, output, ARR_LEN, low_level, high_level), 0);

    // exact comparison
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], ref[i])
            << "Index " << i
            << " Input " << input[i]
            << " Low " << low_level
            << " High " << high_level;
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
    std::cout << "No scalar kernel supported for qhl_clipping_aw\n";
    return 0;
#endif
}
