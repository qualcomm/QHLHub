/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_copysign_h.cpp

@brief
    Accuracy test for qhmath_copysign_h(scalar) function

=============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <algorithm>
#include <iostream>
#if (RUN_ON_HVX!=1)
#include "qhmath.h"
#endif

/* -------------------------------------------------------------------------- */
/* Scalar wrapper helper APIs                                                 */
/* -------------------------------------------------------------------------- */

static int16_t qhl_copysign_h(int16_t x, int16_t k)
{
#if (RUN_ON_HVX == 1)
    return 0;
#else
    return qhmath_copysign_h(x, k);
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper macros (same style as reference)                                    */
/* -------------------------------------------------------------------------- */

static const int N_SAMPLES = 1 << 16;

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// Reference copysign implementation
static int16_t ref_copysign(int16_t x, int16_t k) {
    int16_t abs_val = (x < 0) ? -x : x;
    bool is_negative = (k < 0);

    if (x == (int16_t)0x8000) {
        return is_negative ? x : 0x7fff;
    }

    return is_negative ? -abs_val : abs_val;
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

// Scalar API ? no pointer validation required
TEST(CopySignHTest, DummyInvalidInputs) {
    SUCCEED();
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(CopySignHTest, ValidInputs) {
    for (int16_t k = -1; k <= 1; ++k) {
        for (int x_i = 0; x_i < N_SAMPLES; ++x_i) {
            int16_t input  = static_cast<int16_t>(x_i);
            int16_t ref    = ref_copysign(input, k);
            int16_t output = qhl_copysign_h(input, k);

            EXPECT_EQ(output, ref)
                << " Input " << input
                << " Sign " << k;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
#if(RUN_ON_HVX ==1)
    std::cout<<"Kernel not supported for vector qhl_copysign_h"<<std::endl;
    return 0;
#endif
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
