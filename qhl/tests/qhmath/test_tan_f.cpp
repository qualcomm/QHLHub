/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_tan_f.cpp

@brief
    Accuracy test for qhmath_tan_f(scalar) function

=============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <iostream>
#if (RUN_ON_HVX!=1)
    #include "qhmath.h"
#else
    #define M_PI            3.14159265358979323846  /**< Pi, the ratio of a circle’s circumference to its diameter */
    #define M_PI_2          1.57079632679489661923  /**< M_PI/2 */
    #define M_PI_4          0.78539816339744830962  /**< M_PI/4 */
#endif

/* -------------------------------------------------------------------------- */
/* Scalar wrapper helper APIs                                                 */
/* -------------------------------------------------------------------------- */

static float qhl_tan_f(float x)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_tan_f(x);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data (same style as reference)                                      */
/* -------------------------------------------------------------------------- */

static const float test_inputs[] =
{
    -0.0,
    +0.0,
    M_PI,
    -M_PI,
    M_PI_2,
    -M_PI_2,
    M_PI_4,
    -M_PI_4,
    5000000.0f,
    18.1f,
};

#define ARR_LEN (sizeof(test_inputs) / sizeof(*test_inputs))

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference output using tan
static void generate_ref_output(const float *in,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = std::tan(in[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// Scalar API → no pointer checks
TEST(TanFTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(TanFTest, ValidInputs) {
    float output[ARR_LEN];
    float ref[ARR_LEN];

    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    generate_ref_output(test_inputs, ref, ARR_LEN);

    const float tolerance = 1e-4f; // relaxed because tan unstable near pi/2

    for (size_t i = 0; i < ARR_LEN; ++i) {
        output[i] = qhl_tan_f(test_inputs[i]);

        EXPECT_NEAR(output[i], ref[i], tolerance)
            << "Index " << i << " Input " << test_inputs[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_tan_f"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
