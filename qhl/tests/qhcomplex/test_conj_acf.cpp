/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_conj_acf.cpp

@brief
    Accuracy test for qhcomplex_hvx_conj_acf (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#if RUN_ON_HVX == 1
#include <iostream>
extern "C" {
#include "qhcomplex_hvx.h"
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

#ifndef ARR_LEN
#define ARR_LEN 100
#endif

static _Complex float input[ARR_LEN] __attribute__((aligned(128)));
static _Complex float output[ARR_LEN] __attribute__((aligned(128)));
static _Complex float ref[ARR_LEN];

static void fill_input(_Complex float *arr, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++) {
        float real = (float)(i % 20) / 10.0f - 1.0f;
        float imag = (float)(i % 30) / 15.0f - 1.0f;
        arr[i] = (_Complex float){real, imag};
    }
}

static void generate_ref_output(const _Complex float *in, _Complex float *out, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++) {
        out[i] = (_Complex float){__real__ in[i], -__imag__ in[i]};
    }
}

TEST(QhcomplexConjAcf, InvalidInputs)
{
    EXPECT_EQ(qhcomplex_hvx_conj_acf(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhcomplex_hvx_conj_acf(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhcomplex_hvx_conj_acf(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhcomplex_hvx_conj_acf(input, output, 0), -1);
    EXPECT_EQ(qhcomplex_hvx_conj_acf(nullptr, output, 0), -1);
    EXPECT_EQ(qhcomplex_hvx_conj_acf(input, nullptr, 0), -1);
    EXPECT_EQ(qhcomplex_hvx_conj_acf(nullptr, nullptr, 0), -1);
}

TEST(QhcomplexConjAcf, ValidInputs)
{
    fill_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhcomplex_hvx_conj_acf(input, output, ARR_LEN), 0);

    for (uint32_t i = 0; i < ARR_LEN; i++) {
        float dut_real = __real__ output[i];
        float dut_imag = __imag__ output[i];
        float ref_real = __real__ ref[i];
        float ref_imag = __imag__ ref[i];

        float real_diff = std::fabs(dut_real - ref_real);
        float imag_diff = std::fabs(dut_imag - ref_imag);
        float ref_mag = std::sqrt(ref_real * ref_real + ref_imag * ref_imag);
        float rel_error = std::sqrt(real_diff * real_diff + imag_diff * imag_diff) / (ref_mag + 1e-10f);

        EXPECT_LE(rel_error, 1e-5f)
            << "Index " << i
            << " Input (" << __real__ input[i] << ", " << __imag__ input[i] << ")"
            << " dut=(" << dut_real << ", " << dut_imag << ")"
            << " ref=(" << ref_real << ", " << ref_imag << ")";
    }
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if __HEXAGON_ARCH__ >= 68
    return RUN_ALL_TESTS();
#else
    std::cout << "HVX complex not supported for this architecture\n";
    return 0;
#endif
}
#else
int main() {
    std::cout << "No scalar kernel supported for qhl_conj_acf\n";
    return 0;
}
#endif // RUN_ON_HVX == 1
