/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_cosh_f.cpp

@brief
    Accuracy test for qhmath_cosh_f(scalar) function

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

static float qhl_cosh_f(float x)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_cosh_f(x);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data (same style as reference)                                      */
/* -------------------------------------------------------------------------- */

static const float test_inputs[] =
{
    0.0f,
   -0.0f,
    0.0001f,
   -0.0001f,
    0.31f,
   -0.31f,
    0.50012f,
   -0.50012f,
    17.0f,
   -17.0f,
    90.1234f,
   -90.1234f,
    190000.0f,
    2000000.0f,
};

#define ARR_LEN (sizeof(test_inputs) / sizeof(*test_inputs))

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference output using scalar cosh
static void generate_ref_output(const float *in,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = std::cosh(in[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// Scalar API → no pointer checks
TEST(CoshFTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(CoshFTest, ValidInputs) {
    float output[ARR_LEN];
    float ref[ARR_LEN];

    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    generate_ref_output(test_inputs, ref, ARR_LEN);

    const float tolerance = 1e-4f; // relaxed for exponential growth

    for (size_t i = 0; i < ARR_LEN; ++i) {
        output[i] = qhl_cosh_f(test_inputs[i]);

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
    std::cout<<"Kernel not supported for vector qhl_cosh_f"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
