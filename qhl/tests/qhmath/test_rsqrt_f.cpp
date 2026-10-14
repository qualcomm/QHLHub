/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_rsqrt_f.cpp

@brief
    Accuracy test for qhmath_rsqrt_f(scalar) function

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

static float qhl_rsqrt_f(float x)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_rsqrt_f(x);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data (same style as reference)                                      */
/* -------------------------------------------------------------------------- */

static const float test_inputs[] =
{
    -0.0,
    +0.0,
    -1.0,
    1.0,
    0.25,
    0.01,
    0.0000000001,
    2.700999498367309400000000000000e-026,
    3.900998353958130100000000000000e-023,
    1.001000046730041500000000000000e+000,
};

#define ARR_LEN (sizeof(test_inputs) / sizeof(*test_inputs))

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference output using 1/sqrt(x)
static void generate_ref_output(const float *in,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        if (in[i] == 0.0f && std::signbit(in[i])) {
            out[i] = NAN;
        }
        else {
            out[i] = 1.0f / std::sqrt(in[i]);
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// Scalar API → no pointer checks
TEST(RSqrtFTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(RSqrtFTest, ValidInputs) {
    float output[ARR_LEN];
    float ref[ARR_LEN];

    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    generate_ref_output(test_inputs, ref, ARR_LEN);

    const float tolerance = 1e-4f; // sqrt + division → relaxed tolerance

    for (size_t i = 0; i < ARR_LEN; ++i) {
        output[i] = qhl_rsqrt_f(test_inputs[i]);

        // Handle NaN (negative input)
        if (std::isnan(ref[i])) {
            EXPECT_TRUE(std::isnan(output[i]))
                << "Index " << i << " Input " << test_inputs[i];
        }
        // Handle INF (1/sqrt(0) → INF)
        else if (std::isinf(ref[i])) {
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
    std::cout<<"Kernel not supported for vector qhl_rsqrt_f"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
