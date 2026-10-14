/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_acos_f.cpp

@brief
    Accuracy test for qhmath_acos_f(scalar) function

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

static float qhl_acos_f(float x)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_acos_f(x);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data (same style as reference)                                      */
/* -------------------------------------------------------------------------- */

static const float test_inputs[] =
{
    +1.0,
    1.5,
    -1.5,
    150.0,
    -150.0,
    0.5,
    -0.5,
    0.25,
    -0.25,
};

#define ARR_LEN (sizeof(test_inputs) / sizeof(*test_inputs))

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference output using scalar acos
static void generate_ref_output(const float *in,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = std::acos(in[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// Scalar → no pointer-based invalid inputs
TEST(AcosFTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(AcosFTest, ValidInputs) {
    float output[ARR_LEN];
    float ref[ARR_LEN];

    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    generate_ref_output(test_inputs, ref, ARR_LEN);

    for (size_t i = 0; i < ARR_LEN; ++i) {
        output[i] = qhl_acos_f(test_inputs[i]);

        if (std::isnan(ref[i])) {
            EXPECT_TRUE(std::isnan(output[i]))
                << "Index " << i << " Input " << test_inputs[i];
        }
        else {
            EXPECT_NEAR(output[i], ref[i], 1e-4f)
                << "Index " << i << " Input " << test_inputs[i];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_acos_f"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
