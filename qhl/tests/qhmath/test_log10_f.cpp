/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_log10_f.cpp

@brief
    Accuracy test for qhmath_log10_f(scalar) function

=============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cmath>
#include <algorithm>
#include <iostream>
#if (RUN_ON_HVX!=1)
    #include "qhmath.h"
#else
    #define M_E             2.7182818284590452354   /**< The base of natural logarithms (Euler's number) */
#endif

/* -------------------------------------------------------------------------- */
/* Scalar wrapper helper APIs                                                 */
/* -------------------------------------------------------------------------- */

static float qhl_log10_f(float x)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_log10_f(x);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data (same style as reference)                                      */
/* -------------------------------------------------------------------------- */

static const float test_inputs[] =
{
    -0.0,
    +0.0,
    1.0f,
    -5.0f,
    M_E,
    10.0f,
    10000.0f,
    1024.0f,
};

#define ARR_LEN (sizeof(test_inputs) / sizeof(*test_inputs))

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference output using log10
static void generate_ref_output(const float *in,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        if (in[i] == 0.0f) {
            out[i] = -INFINITY;
        }
        else {
            out[i] = std::log10(in[i]);
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// Scalar API → no pointer checks
TEST(Log10FTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(Log10FTest, ValidInputs) {
    float output[ARR_LEN];
    float ref[ARR_LEN];

    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    generate_ref_output(test_inputs, ref, ARR_LEN);

    const float tolerance = 1e-5f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        output[i] = qhl_log10_f(test_inputs[i]);

        // Handle NaN (negative inputs)
        if (std::isnan(ref[i])) {
             EXPECT_TRUE(std::isnan(output[i]))
                 << "Index " << i << " Input " << test_inputs[i];
        }
        // Handle INF (log10(0) → -INF)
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
    std::cout<<"Kernel not supported for vector qhl_log10_f"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
