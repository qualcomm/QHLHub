/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_abs_h.cpp

@brief
    Accuracy test for qhmath_abs_h(scalar) function

=============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <algorithm>
#include <iostream>
#if (RUN_ON_HVX!=1)
#include "qhmath.h"
#endif

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Scalar wrapper helper APIs                                                 */
/* -------------------------------------------------------------------------- */

static int16_t qhl_abs_h(int16_t x)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_abs_h(x);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data                                                                */
/* -------------------------------------------------------------------------- */

// Same logic as reference (full int16_t range sweep)
static const int N_SAMPLES = 1 << 16;

/* -------------------------------------------------------------------------- */
/* Helper Functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference absolute function
static int16_t ref_abs(int16_t x) {
    if (x == (int16_t)0x8000) {
        return 0x7fff;  // handle overflow case
    }
    return (x < 0) ? -x : x;
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// NOTE: scalar function -> no pointer inputs, so no invalid pointer checks
TEST(AbsHTest, NoInvalidInputs) {
    // Just a dummy pass since scalar function doesn't take pointers
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(AbsHTest, ValidInputs) {
    for (int x_i = 0; x_i < N_SAMPLES; ++x_i) {
        int16_t input    = static_cast<int16_t>(x_i);
        int16_t expected = ref_abs(input);
        int16_t result   = qhl_abs_h(input);

        EXPECT_EQ(result, expected)
            << "Input " << input;
    }
}

/* -------------------------------------------------------------------------- */
/* Edge Case Test (Important for scalar abs)                                  */
/* -------------------------------------------------------------------------- */

TEST(AbsHTest, EdgeCases) {
    // Critical values
    int16_t test_vals[] = {
        0,
        1,
        -1,
        32767,
        -32767,
        (int16_t)0x8000  // -32768 edge case
    };

    for (int i = 0; i < 6; ++i) {
        int16_t input = test_vals[i];
        int16_t expected = ref_abs(input);
        int16_t result = qhl_abs_h(input);

        EXPECT_EQ(result, expected)
            << "Input " << input;
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_abs_h"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
