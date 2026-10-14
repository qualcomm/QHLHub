/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_fir_complex_af.cpp

@brief
    Accuracy test for qhdsp_hvx_fir_complex_af (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#if RUN_ON_HVX == 1
#include <iostream>
extern "C" {
#include "qhdsp_hvx.h"
}

#define VLEN      128
#define N_OUT     100
#define NUM_TAPS  16

static float input_re[N_OUT + NUM_TAPS - 1] __attribute__((aligned(VLEN)));
static float input_im[N_OUT + NUM_TAPS - 1] __attribute__((aligned(VLEN)));
static float taps_re[NUM_TAPS];
static float taps_im[NUM_TAPS];
static float output_re[N_OUT] __attribute__((aligned(VLEN)));
static float output_im[N_OUT] __attribute__((aligned(VLEN)));
static float ref_re[N_OUT];
static float ref_im[N_OUT];

static void fill_input(void)
{
    for (uint32_t i = 0; i < N_OUT + NUM_TAPS - 1; i++) {
        input_re[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
        input_im[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
    }
    for (uint32_t i = 0; i < NUM_TAPS; i++) {
        taps_re[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
        taps_im[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
    }
}

static void generate_ref_output(void)
{
    for (uint32_t i = 0; i < N_OUT; i++) {
        float acc_re = 0.0f;
        float acc_im = 0.0f;
        for (uint32_t tap = 0; tap < NUM_TAPS; tap++) {
            float x_re = input_re[i + tap];
            float x_im = input_im[i + tap];
            float h_re = taps_re[tap];
            float h_im = taps_im[tap];
            acc_re += x_re * h_re - x_im * h_im;
            acc_im += x_re * h_im + x_im * h_re;
        }
        ref_re[i] = acc_re;
        ref_im[i] = acc_im;
    }
}

TEST(QhdspFirComplexAf, InvalidInputs)
{
    EXPECT_EQ(qhdsp_hvx_fir_complex_af(nullptr, input_im, taps_re, taps_im, output_re, output_im, N_OUT, NUM_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_fir_complex_af(input_re, nullptr, taps_re, taps_im, output_re, output_im, N_OUT, NUM_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_fir_complex_af(input_re, input_im, nullptr, taps_im, output_re, output_im, N_OUT, NUM_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_fir_complex_af(input_re, input_im, taps_re, nullptr, output_re, output_im, N_OUT, NUM_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_fir_complex_af(input_re, input_im, taps_re, taps_im, nullptr, output_im, N_OUT, NUM_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_fir_complex_af(input_re, input_im, taps_re, taps_im, output_re, nullptr, N_OUT, NUM_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_fir_complex_af(input_re, input_im, taps_re, taps_im, output_re, output_im, 0, NUM_TAPS), -1);
}

TEST(QhdspFirComplexAf, ValidInputs)
{
    fill_input();
    generate_ref_output();

    EXPECT_EQ(qhdsp_hvx_fir_complex_af(input_re, input_im, taps_re, taps_im, output_re, output_im, N_OUT, NUM_TAPS), 0);

    for (uint32_t i = 0; i < N_OUT; i++) {
        EXPECT_NEAR(output_re[i], ref_re[i], 1e-5f) << "i=" << i << " (re)";
        EXPECT_NEAR(output_im[i], ref_im[i], 1e-5f) << "i=" << i << " (im)";
    }
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if __HEXAGON_ARCH__ >= 68
    return RUN_ALL_TESTS();
#else
    std::cout << "HVX float not supported on this architecture\n";
    return 0;
#endif
}
#else
int main() {
    std::cout << "No scalar kernel supported for qhl_fir_complex_af\n";
    return 0;
}
#endif // RUN_ON_HVX == 1
