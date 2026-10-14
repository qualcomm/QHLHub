/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_pow_f.cpp

@brief
    Accuracy test for qhmath_pow_f(scalar) function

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

static float qhl_pow_f(float x, float y)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_pow_f(x, y);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data (same style as reference)                                      */
/* -------------------------------------------------------------------------- */

static const float test_inputs1[] =
{
    0.0f,
   -0.0f,
    0.0f,
   -0.0f,
    0.0f,
   -0.0f,
    0.0f,
   -0.0f,
    1.0f,
    1.0f,
    1.0f,
    1.0f,
   -1.0f,
   -1.0f,
    2.0f,
    2.0f,
   -2.0f,
   -2.0f,
    4.3f,
    4.3f
};

static const float test_inputs2[] =
{
   -1.0f,
   -1.0f,
   -2.0f,
   -2.0f,
    1.0f,
    1.0f,
    2.0f,
    2.0f,
   -0.0f,
    10.0f,
    0.0f,
   -0.0f,
    1.2f,
   -1.2f,
    4.0f,
   -4.0f,
    4.0f,
   -4.0f,
    6.4f,
   -6.4f
};

#define ARR_LEN (sizeof(test_inputs1) / sizeof(*test_inputs1))

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference output using std::pow
static void generate_ref_output(const float *base,
                                const float *exp,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = static_cast<float>(std::pow(static_cast<double>(base[i]),
                                              static_cast<double>(exp[i])));
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// Scalar API → no pointer checks needed
TEST(PowFTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(PowFTest, ValidInputs) {
    float output[ARR_LEN];
    float ref[ARR_LEN];

    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    generate_ref_output(test_inputs1, test_inputs2, ref, ARR_LEN);

    const float tolerance = 1e-4f; // pow is sensitive numerically

    for (size_t i = 0; i < ARR_LEN; ++i) {
        output[i] = qhl_pow_f(test_inputs1[i], test_inputs2[i]);

        // Handle NaN
        if (std::isnan(ref[i])) {
            EXPECT_TRUE(std::isnan(output[i]))
                << "Index " << i
                << " Base " << test_inputs1[i]
                << " Exp " << test_inputs2[i];
        }
        // Handle INF
        else if (std::isinf(ref[i])) {
            EXPECT_TRUE(std::isinf(output[i]))
                << "Index " << i
                << " Base " << test_inputs1[i]
                << " Exp " << test_inputs2[i];
        }
        else {
            EXPECT_NEAR(output[i], ref[i], tolerance)
                << "Index " << i
                << " Base " << test_inputs1[i]
                << " Exp " << test_inputs2[i];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_pow_f"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
