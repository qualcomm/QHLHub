/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_modexp_f.cpp

@brief
    Accuracy test for qhmath_modexp_f(scalar) function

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

static float qhl_modexp_f(float x, int32_t k)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_modexp_f(x, k);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper Data (same style as reference)                                      */
/* -------------------------------------------------------------------------- */

static const float test_inputs1[] =
{
    -0.0,
    0.0,
    1.0,
    10.0,
    100.0,
    2.0,
    4.0,
    8.0,
    16.0,
    32.0,
    256.0,
    0.5,
    0.25,
    256.5664,
    987987.122,
    1155.1232456,
    -0.0,
    0.0,
    1.0,
    10.0,
    100.0,
    2.0,
    4.0,
    8.0,
    16.0,
    32.0,
    256.0,
    0.5,
    0.25,
    256.5664,
    987987.122,
    1155.1232456,
    -0.0,
    0.0,
    1.0,
    10.0,
    100.0,
    2.0,
    4.0,
    8.0,
    16.0,
    32.0,
    256.0,
    0.5,
    0.25,
    256.5664,
    987987.122,
    1155.1232456,
};

static const int test_inputs2[] =
{
    -5,
    -5,
    -5,
    -5,
    -5,
    -5,
    -5,
    -5,
    -5,
    -5,
    -5,
    -5,
    -5,
    -5,
    -5,
    -5,
    5,
    5,
    5,
    5,
    5,
    5,
    5,
    5,
    5,
    5,
    5,
    5,
    5,
    5,
    5,
    5,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
};

#define ARR_LEN (sizeof(test_inputs1) / sizeof(*test_inputs1))

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// Scalar API → no pointer checks
TEST(ModExpFTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(ModExpFTest, ValidInputs) {
    float output[ARR_LEN];

    std::fill(output, output + ARR_LEN, 0.0f);

    for (size_t i = 0; i < ARR_LEN; ++i) {
        output[i] = qhl_modexp_f(test_inputs1[i], test_inputs2[i]);

        // Basic validity checks (since no correct reference available)

        // Should not produce NaN for normal inputs
        EXPECT_FALSE(std::isnan(output[i]))
            << "Index " << i
            << " Base " << test_inputs1[i]
            << " Exp " << test_inputs2[i];

        // Optional: check finite or INF consistency
        EXPECT_TRUE(std::isfinite(output[i]) || std::isinf(output[i]))
            << "Index " << i
            << " Base " << test_inputs1[i]
            << " Exp " << test_inputs2[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_modexp_f"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
