/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_abs_ah.cpp

@brief
    Accuracy test for qhmath_abs_ah(scalar) function

=============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <algorithm>
#include <iostream>
#if (RUN_ON_HVX!=1)
#include "qhmath.h"
#else
#define int16_a8_t __attribute__ ((__aligned__(8))) int16_t    /**< 8-byte aligned int16_t */
#endif

#ifndef TEST_DATA_CNT
#define TEST_DATA_CNT 1024
#endif

/* -------------------------------------------------------------------------- */
/* Scalar wrapper helper APIs                                                 */
/* -------------------------------------------------------------------------- */

static int32_t qhl_abs_ah(int16_a8_t *input, int16_a8_t *output, uint32_t size)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_abs_ah(input, output, size);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data                                                                */
/* -------------------------------------------------------------------------- */

// Same range as reference file
static const int16_t range_lo = -32765;
static const int16_t range_hi =  32765;

/* -------------------------------------------------------------------------- */
/* Helper Functions                                                           */
/* -------------------------------------------------------------------------- */

// Random input generator
static void fill_random_input(int16_a8_t *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        arr[i] = static_cast<int16_t>(
            range_lo + (rand() % (range_hi - range_lo + 1))
        );
    }
}

// Reference output generator
static void generate_ref_output(const int16_a8_t *in,
                                int16_a8_t *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        int16_t val = in[i];
        out[i] = (val < 0) ? -val : val;
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(AbsAHTest, InvalidInputs) {
    int16_a8_t input[TEST_DATA_CNT];
    int16_a8_t output[TEST_DATA_CNT];

    fill_random_input(input, TEST_DATA_CNT);

    EXPECT_EQ(qhl_abs_ah(nullptr, output, TEST_DATA_CNT), -1);
    EXPECT_EQ(qhl_abs_ah(input, nullptr, TEST_DATA_CNT), -1);
    EXPECT_EQ(qhl_abs_ah(nullptr, nullptr, TEST_DATA_CNT), -1);
    EXPECT_EQ(qhl_abs_ah(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(AbsAHTest, ValidInputs) {
    int16_a8_t input[TEST_DATA_CNT];
    int16_a8_t output[TEST_DATA_CNT];
    int16_a8_t ref[TEST_DATA_CNT];

    std::fill(input, input + TEST_DATA_CNT, 0);
    std::fill(output, output + TEST_DATA_CNT, 0);
    std::fill(ref, ref + TEST_DATA_CNT, 0);

    fill_random_input(input, TEST_DATA_CNT);
    generate_ref_output(input, ref, TEST_DATA_CNT);

    EXPECT_EQ(qhl_abs_ah(input, output, TEST_DATA_CNT), 0);

    // Exact match expected
    for (size_t i = 0; i < TEST_DATA_CNT; ++i) {
        EXPECT_EQ(output[i], ref[i])
            << "Index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_abs_ah"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
