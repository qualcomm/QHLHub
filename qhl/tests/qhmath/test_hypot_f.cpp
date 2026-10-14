/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_hypot_f.cpp

@brief
    Accuracy test for qhmath_hypot_f(scalar) function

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

static float qhl_hypot_f(float x, float y)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_hypot_f(x, y);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data (same style as reference)                                      */
/* -------------------------------------------------------------------------- */

static const float test_inputs1[] =
{
    3.0000000,
    -3.0000000,
    4.0000000,
    4.0000000,
    -3.0000000,
    -8.0668488,
    4.3452396,
    -8.3814335,
    -6.5316734,
};

static const float test_inputs2[] =
{
    4.0000000,
    4.0000000,
    3.0000000,
    -3.0000000,
    -4.0000000,
    4.5356627,
    -8.8879910,
    -2.7636073,
    4.5675354,
};

#define ARR_LEN (sizeof(test_inputs1) / sizeof(*test_inputs1))

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference output using hypot
static void generate_ref_output(const float *a,
                                const float *b,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = std::hypot(a[i], b[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// Scalar API → no pointer checks
TEST(HypotFTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(HypotFTest, ValidInputs) {
    float output[ARR_LEN];
    float ref[ARR_LEN];

    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    generate_ref_output(test_inputs1, test_inputs2, ref, ARR_LEN);

    const float tolerance = 1e-4f; // sqrt-based → small relaxation

    for (size_t i = 0; i < ARR_LEN; ++i) {
        output[i] = qhl_hypot_f(test_inputs1[i], test_inputs2[i]);

        EXPECT_NEAR(output[i], ref[i], tolerance)
            << "Index " << i
            << " A " << test_inputs1[i]
            << " B " << test_inputs2[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_hypot_f"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
