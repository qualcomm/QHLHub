/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_cpow_f.cpp

@brief
    Accuracy test for qhcomplex_cpow_f(scalar) function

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
#define REL_TOL    1e-5f

static _Complex float qhl_cpow_f(_Complex float base, _Complex float exp){
#if (RUN_ON_HVX != 1)
    return qhcomplex_cpow_f(base, exp);
#else
    return 0;
#endif
}

static void fill_random_input(_Complex float *input, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++) {
        float re = -2.0f + 4.0f * ((float)rand() / (float)RAND_MAX);
        float im = -2.0f + 4.0f * ((float)rand() / (float)RAND_MAX);
        input[i] = (_Complex float){re, im};
    }
}

static _Complex float generate_ref_output(_Complex float base, _Complex float exp)
{
    std::complex<float> r = std::pow(std::complex<float>(__real__ base, __imag__ base),
                                     std::complex<float>(__real__ exp,  __imag__ exp));
    return (_Complex float){r.real(), r.imag()};
}

TEST(QhcomplexCpowF, InvalidInputs)
{
    GTEST_SKIP() << "qhcomplex_cpow_f is a scalar API with no pointer inputs; no invalid input check applicable.";
}

TEST(QhcomplexCpowF, ValidInputs)
{
    static _Complex float base[NUM_ITERS];
    static _Complex float exponent[NUM_ITERS];
    fill_random_input(base,     NUM_ITERS);
    fill_random_input(exponent, NUM_ITERS);

    for (int i = 0; i < NUM_ITERS; i++) {
        _Complex float ref = generate_ref_output(base[i], exponent[i]);
        _Complex float dut = qhl_cpow_f(base[i], exponent[i]);
        float tol_re = REL_TOL * std::fmax(1.0f, std::fabs(__real__ ref));
        float tol_im = REL_TOL * std::fmax(1.0f, std::fabs(__imag__ ref));
        EXPECT_NEAR(__real__ dut, __real__ ref, tol_re) << "Real mismatch at index " << i;
        EXPECT_NEAR(__imag__ dut, __imag__ ref, tol_im) << "Imag mismatch at index " << i;
    }
}

// ---------------------------------------------------------------------------
// Entry point for standalone execution
// ---------------------------------------------------------------------------
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
#if (RUN_ON_HVX == 1)
    std::cout << "No vector kernel supported for qhl_cpow_f\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}

