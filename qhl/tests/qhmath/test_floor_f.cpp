/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_floor_f.cpp

@brief
    Accuracy test for qhmath_floor_f(scalar) function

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

static float qhl_floor_f(float x)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_floor_f(x);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data (same style as reference)                                      */
/* -------------------------------------------------------------------------- */

static const float test_inputs[] =
{
     0.0000000f,
    -0.0000000f,
    -512.0004880f,
     512.0004880f,
    -88.0449830f,
     88.0449830f,
    -0.9375000f,
     0.9375000f,
    -8.0668488f,
     4.3452396f,
    -8.3814335f,
    -6.5316734f,
     9.2670574f,
     0.6619859f,
    -0.4066039f,
     0.5617598f,
     0.7741523f,
    -0.6787637f,
     4176827.7500000f,
    -4176827.7500000f
};

#define ARR_LEN (sizeof(test_inputs) / sizeof(*test_inputs))

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference output using std::floor
static void generate_ref_output(const float *in,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = std::floor(in[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// Scalar API → no pointer checks
TEST(FloorFTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(FloorFTest, ValidInputs) {
    float output[ARR_LEN];
    float ref[ARR_LEN];

    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    generate_ref_output(test_inputs, ref, ARR_LEN);

    for (size_t i = 0; i < ARR_LEN; ++i) {
        output[i] = qhl_floor_f(test_inputs[i]);

        EXPECT_EQ(output[i], ref[i])
            << "Index " << i << " Input " << test_inputs[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_floor_f"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
