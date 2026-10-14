/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_atan2_f.cpp

@brief
    Accuracy test for qhmath_atan2_f(scalar) function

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

static float qhl_atan2_f(float x, float y)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_atan2_f(x, y);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data (same style as reference)                                      */
/* -------------------------------------------------------------------------- */

static const float test_inputs1[] =
{
    -0x1.0223ap+3,
    0x1.161868p+2,
    -0x1.0c34b4p+3,
    -0x1.a206fp+2,
    0x1.288bbcp+3,
    -0x1.9ccd8cp+2,
    0x1.f6f80ep+2,
    -0x1.95882cp-1,
    0x1.3b3d62p-1,
    1.0,
    1.0,
    -1.0,
    -1.0,
    10.0,
    0.0,
    -0.0,
    0.0,
    -0.0,
    0.0,
    -0.0,
    0.0,
    -0.0,
    -2.0,
    -2.0,
    3.0,
    3.0,
};

static const float test_inputs2[] =
{
    0x1.22484cp+2,
    -0x1.1c6a6cp+3,
    -0x1.61bde2p+1,
    0x1.24528p+2,
    0x1.33eddap+2,
    0x1.52fb12p-1,
    0x1.ab3ff8p-5,
    0x1.eb4a2ep+2,
    0x1.018606p+1,
    1.0,
    -1.0,
    -1.0,
    1.0,
    20.0,
    -2.0,
    -2.0,
    -0.0,
    -0.0,
    2.0,
    2.0,
    +0.0,
    +0.0,
    +0.0,
    -0.0,
    +0.0,
    -0.0,
};

#define ARR_LEN (sizeof(test_inputs1) / sizeof(*test_inputs1))

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference output (correct)
static void generate_ref_output(const float *y,
                                const float *x,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = std::atan2(y[i], x[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(Atan2FTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(Atan2FTest, ValidInputs) {
    float output[ARR_LEN];
    float ref[ARR_LEN];

    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    generate_ref_output(test_inputs1, test_inputs2, ref, ARR_LEN);

    for (size_t i = 0; i < ARR_LEN; ++i) {
        output[i] = qhl_atan2_f(test_inputs1[i], test_inputs2[i]);

        if (std::isnan(ref[i])) {
            EXPECT_TRUE(std::isnan(output[i]))
                << "Index " << i
                << " y " << test_inputs1[i]
                << " x " << test_inputs2[i];
        } else {
            EXPECT_NEAR(output[i], ref[i], 1e-5f)
                << "Index " << i
                << " y " << test_inputs1[i]
                << " x " << test_inputs2[i];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_atan2_f"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
