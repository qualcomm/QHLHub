/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_cacosh_f.cpp

@brief
    Accuracy test for qhcomplex_cacosh_f(scalar) function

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

static _Complex float qhl_cacosh_f(_Complex float z){
#if (RUN_ON_HVX != 1)
    return qhcomplex_cacosh_f(z);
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

static void check_roundtrip(_Complex float input, _Complex float dut, int idx)
{
    /* acosh has two valid branches: w and -w (since cosh(w)=cosh(-w)).
       Validate by round-trip: cosh(dut) must equal input. */
    std::complex<float> w(__real__ dut, __imag__ dut);
    std::complex<float> recovered = std::cosh(w);
    std::complex<float> in(__real__ input, __imag__ input);
    EXPECT_NEAR(recovered.real(), in.real(), TOLERANCE) << "cosh(dut).real mismatch at index " << idx;
    EXPECT_NEAR(recovered.imag(), in.imag(), TOLERANCE) << "cosh(dut).imag mismatch at index " << idx;
}

TEST(QhcomplexCacoshF, InvalidInputs)
{
    GTEST_SKIP() << "qhcomplex_cacosh_f is a scalar API with no pointer inputs; no invalid input check applicable.";
}

TEST(QhcomplexCacoshF, ValidInputs)
{
    static _Complex float input[NUM_ITERS];
    fill_random_input(input, NUM_ITERS);

    for (int i = 0; i < NUM_ITERS; i++) {
        _Complex float dut = qhl_cacosh_f(input[i]);
        check_roundtrip(input[i], dut, i);
    }
}

// ---------------------------------------------------------------------------
// Entry point for standalone execution
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
#if (RUN_ON_HVX == 1)
    std::cout << "No vector kernel supported for qhl_cacosh_f\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}
