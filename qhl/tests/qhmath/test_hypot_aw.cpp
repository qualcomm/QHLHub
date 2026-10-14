/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_hypot_aw.cpp
 @brief     Accuracy test for qhmath_hvx_hypot_aw(vector) function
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

int32_t qhl_hypot_aw(int32_t *restrict input_1, int32_t *restrict input_2, int32_t *restrict output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_hypot_aw(input_1, input_2, output, size);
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
    { INT32_MIN, -1000 },
    { -1000,      1000 },
    { 1000,   INT32_MAX }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

// Q-format scaling
static const float SCALE_Q31 = 2147483648.0f; // 2^31
static const float SCALE_Q30 = 1073741824.0f; // 2^30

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
        float af = static_cast<float>(a[i]) / SCALE_Q31;
        float bf = static_cast<float>(b[i]) / SCALE_Q31;

        float result = sqrt(af * af + bf * bf);

        out[i] = static_cast<int32_t>(result * SCALE_Q30);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(HypotHVX_Int32_Test, InvalidInputs) {
    fill_random_input(input1, ARR_LEN);
    fill_random_input(input2, ARR_LEN);

    EXPECT_EQ(qhl_hypot_aw(nullptr, input2, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_hypot_aw(input1, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_hypot_aw(input1, input2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_hypot_aw(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_hypot_aw(input1, input2, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(HypotHVX_Int32_Test, ValidInputs) {
    std::fill(input1, input1 + ARR_LEN, 0);
    std::fill(input2, input2 + ARR_LEN, 0);
    std::fill(output, output + ARR_LEN, 0);
    std::fill(ref, ref + ARR_LEN, 0);

    fill_random_input(input1, ARR_LEN);
    fill_random_input(input2, ARR_LEN);

    generate_ref_output(input1, input2, ref, ARR_LEN);

    EXPECT_EQ(qhl_hypot_aw(input1, input2, output, ARR_LEN), 0);

    const int32_t tolerance = 26977042; // from reference

    for (size_t i = 0; i < ARR_LEN; ++i) {
        int32_t error = ref[i] - output[i];
        if (error < 0) error = -error;

        EXPECT_LE(error, tolerance)
            << "Index " << i
            << " InputA " << input1[i]
            << " InputB " << input2[i]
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
    std::cout << "No scalar kernel supported for qhl_hypot_aw\n";
    return 0;
#endif
}
