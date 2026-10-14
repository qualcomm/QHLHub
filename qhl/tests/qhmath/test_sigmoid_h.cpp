/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_sigmoid_h.cpp

@brief
    Accuracy test for qhmath_sigmoid_h(scalar) function

=============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <iostream>
#if (RUN_ON_HVX!=1)
#include "qhmath.h"
#endif

/* -------------------------------------------------------------------------- */
/* Scalar wrapper helper APIs                                                 */
/* -------------------------------------------------------------------------- */

static float qhl_sigmoid_f(float x)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_sigmoid_f(x);
#endif
}

static int16_t qhl_sigmoid_h(int16_t x)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_sigmoid_h(x);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper macros (from reference style)                                       */
/* -------------------------------------------------------------------------- */

static const int N_SAMPLES = 1 << 16;

#define MAX_INT_16_NUM_F 32768.0f

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference sigmoid (float-based like reference file)
static int16_t ref_sigmoid(int16_t x) {
    float x_f = (float)x / MAX_INT_16_NUM_F;
    x_f *= 8.0f;  // scale (same as reference)

    float y_f = qhl_sigmoid_f(x_f);

    return (int16_t)(y_f * MAX_INT_16_NUM_F);
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// Scalar function → no pointer-based invalid inputs
TEST(SigmoidHTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(SigmoidHTest, ValidInputs) {
    for (int i = 0; i < N_SAMPLES; ++i) {
        int16_t input  = static_cast<int16_t>(i);
        int16_t ref    = ref_sigmoid(input);
        int16_t output = qhl_sigmoid_h(input);

        // allow small tolerance (fixed-point approx)
        EXPECT_NEAR(output, ref, 2)
            << " Input " << input;
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_sigmoid_h"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
