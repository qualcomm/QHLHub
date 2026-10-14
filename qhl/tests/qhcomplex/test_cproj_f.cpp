/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_cproj_f.cpp

@brief
    Accuracy test for qhcomplex_cproj_f(scalar) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cmath>
#include <complex>
#include <cstdint>
#include <cstddef>
#include <cstdlib>
extern "C" {
#if RUN_ON_HVX != 1
#include "qhcomplex.h"
#else
#define complex _Complex /**< complex type */
#define _Complex_I (0.0f+1.0fi) /**< the complex unit i */
#define I _Complex_I /**< the complex or imaginary unit i */
#endif
}
#ifdef complex
#undef complex
#endif
#ifdef I
#undef I
#endif
#ifdef _Complex_I
#undef _Complex_I
#endif
#include "qhl_common.h"

#define NUM_ITERS  100
#define TOLERANCE  1e-5f

static _Complex float qhl_cproj_f(_Complex float z){
#if (RUN_ON_HVX != 1)
    return qhcomplex_cproj_f(z);
#else
    return 0;
#endif
}

static void fill_random_input(_Complex float *input, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++) {
        float re = -10.0f + 20.0f * ((float)rand() / (float)RAND_MAX);
        float im = -10.0f + 20.0f * ((float)rand() / (float)RAND_MAX);
        input[i] = (_Complex float){re, im};
    }
}

static _Complex float generate_ref_output(_Complex float z)
{
    /* cproj: finite z maps to itself; any infinity maps to (+inf, copysign(0, im)) */
    if (std::isinf(__real__ z) || std::isinf(__imag__ z))
        return (_Complex float){INFINITY, std::copysign(0.0f, __imag__ z)};
    return z;
}

TEST(QhcomplexCprojF, InvalidInputs)
{
    GTEST_SKIP() << "qhcomplex_cproj_f is a scalar API with no pointer inputs; no invalid input check applicable.";
}

TEST(QhcomplexCprojF, ValidInputs)
{
    static _Complex float input[NUM_ITERS];
    fill_random_input(input, NUM_ITERS);

    for (int i = 0; i < NUM_ITERS; i++) {
        _Complex float ref = generate_ref_output(input[i]);
        _Complex float dut = qhl_cproj_f(input[i]);
        EXPECT_NEAR(__real__ dut, __real__ ref, TOLERANCE) << "Real mismatch at index " << i;
        EXPECT_NEAR(__imag__ dut, __imag__ ref, TOLERANCE) << "Imag mismatch at index " << i;
    }
}

// ---------------------------------------------------------------------------
// Entry point for standalone execution
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
#if (RUN_ON_HVX == 1)
    std::cout << "No vector kernel supported for qhl_cproj_f\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}

