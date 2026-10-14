/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_cot_f.cpp

@brief
    Accuracy test for qhmath_cot_f(scalar) function

=============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <iostream>
#if (RUN_ON_HVX!=1)
    #include "qhmath.h"
#else
    #define M_PI_4          0.78539816339744830962  /**< M_PI/4 */
#endif

/* -------------------------------------------------------------------------- */
/* Scalar wrapper helper APIs                                                 */
/* -------------------------------------------------------------------------- */

static float qhl_cot_f(float x)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_cot_f(x);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data (same style as reference)                                      */
/* -------------------------------------------------------------------------- */

static const float test_inputs[] =
{
    0.0,
    -0.0,
    0.7,
    -0.7,
    M_PI_4, // pi/4
    0.0001,
    190000.0,
    2000000.0,
    1.6101720e+0,
    6.5081270e-1,
    9.6070570e-1,
    -1.4619480e+0,
    1.0555760e+0,
    6.5191730e-1,
    1.3674480e+0,
    -2.1763320e+0,
    1.9753620e-1,
    7.0250490e-1,
    -9.3572910e+1,
    -5.8672100e+1,
     1.8013090e+2,
     2.0801900e+1,
    -1.4519180e+2,
     4.1483930e+1,
     7.5153370e+1,
     8.8144220e+1,
     1.8425780e+1,
     4.1441680e+1,
    -9.3973240e+1,
     1.2997560e+1,
    -1.7563500e+1,
    -5.0899510e+1,
     2.7882770e+1,
     4.4369480e+1,
    -1.3889530e+2,
     2.5465690e+1,
    -1.6252680e+0,
    -9.5459260e+1,
};

#define ARR_LEN (sizeof(test_inputs) / sizeof(*test_inputs))

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference output using cot = 1 / tan
static void generate_ref_output(const float *in,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        float t = std::tan(in[i]);
        out[i] = 1.0f / t;
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// Scalar API → no pointer checks
TEST(CotFTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(CotFTest, ValidInputs) {
    float output[ARR_LEN];
    float ref[ARR_LEN];

    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    generate_ref_output(test_inputs, ref, ARR_LEN);

    const float tolerance = 1e-4f; // relaxed due to tan instability

    for (size_t i = 0; i < ARR_LEN; ++i) {
        output[i] = qhl_cot_f(test_inputs[i]);

        // Handle INF (tan near 0 → cot → inf)
        if (std::isinf(ref[i])) {
            EXPECT_TRUE(std::isinf(output[i]))
                << "Index " << i << " Input " << test_inputs[i];
        }
        else {
            EXPECT_NEAR(output[i], ref[i], tolerance)
                << "Index " << i << " Input " << test_inputs[i];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_cot_f"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
