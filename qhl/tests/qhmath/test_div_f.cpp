/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_div_f.cpp

@brief
    Accuracy test for qhmath_div_f(scalar) function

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

static float qhl_div_f(float x, float y)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_div_f(x, y);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data (same style as reference)                                      */
/* -------------------------------------------------------------------------- */

static const float test_inputs1[] =
{
    0.0,
    0.0,
    -0.0,
    -0.0,
    2341.234214,
    459.2196849,
    1,
};

static const float test_inputs2[] =
{
    0.0,
    -0.0,
    0.0,
    -0.0,
    232.12342,
    5.248465,
    1.5,
};

#define ARR_LEN (sizeof(test_inputs1) / sizeof(*test_inputs1))

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference output using standard division
static void generate_ref_output(const float *a,
                                const float *b,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = a[i] / b[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// Scalar API → no pointer invalid checks
TEST(DivFTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(DivFTest, ValidInputs) {
    float output[ARR_LEN];
    float ref[ARR_LEN];

    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    generate_ref_output(test_inputs1, test_inputs2, ref, ARR_LEN);

    const float tolerance = 1e-5f;

    for (size_t i = 0; i < ARR_LEN; ++i) {
        output[i] = qhl_div_f(test_inputs1[i], test_inputs2[i]);

        // Handle NaN (0/0 cases)
        if (std::isnan(ref[i])) {
            EXPECT_TRUE(std::isnan(output[i]))
                << "Index " << i
                << " A " << test_inputs1[i]
                << " B " << test_inputs2[i];
        }
        else {
            EXPECT_NEAR(output[i], ref[i], tolerance)
                << "Index " << i
                << " A " << test_inputs1[i]
                << " B " << test_inputs2[i];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_div_f"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
