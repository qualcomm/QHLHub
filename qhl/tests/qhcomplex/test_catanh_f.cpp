/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_catanh_f.cpp

@brief
    Accuracy test for qhcomplex_catanh_f(scalar) function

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

static _Complex float qhl_catanh_f(_Complex float z){
#if (RUN_ON_HVX != 1)
    return qhcomplex_catanh_f(z);
#else
    return 0;
#endif
}

static void fill_random_input(_Complex float *input, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++) {
        float re = -4.0f + 8.0f * ((float)rand() / (float)RAND_MAX);
        float im = -4.0f + 8.0f * ((float)rand() / (float)RAND_MAX);
        input[i] = (_Complex float){re, im};
    }
}

static _Complex float generate_ref_output(_Complex float z)
{
    std::complex<float> r = std::atanh(std::complex<float>(__real__ z, __imag__ z));
    return (_Complex float){r.real(), r.imag()};
}

TEST(QhcomplexCatanhF, InvalidInputs)
{
    GTEST_SKIP() << "qhcomplex_catanh_f is a scalar API with no pointer inputs; no invalid input check applicable.";
}

TEST(QhcomplexCatanhF, ValidInputs)
{
    static _Complex float input[NUM_ITERS];
    fill_random_input(input, NUM_ITERS);

    for (int i = 0; i < NUM_ITERS; i++) {
        _Complex float ref = generate_ref_output(input[i]);
        _Complex float dut = qhl_catanh_f(input[i]);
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
    std::cout << "No vector kernel supported for qhl_catanh_f\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}

