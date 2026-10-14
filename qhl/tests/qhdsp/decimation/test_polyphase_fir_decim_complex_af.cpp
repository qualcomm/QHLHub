/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_polyphase_fir_decim_complex_af.cpp

@brief
    Accuracy test for qhdsp_hvx_polyphase_fir_decim_complex_af (vector)
    function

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
#define M_DECIM   4
#define N_TAPS    64
#define N_INPUT   300
#define N_OUTPUT  (N_INPUT / M_DECIM)

static float input[N_INPUT * 2] __attribute__((aligned(VLEN)));
static float coeffs[N_TAPS] __attribute__((aligned(VLEN)));
static float output[N_OUTPUT * 2] __attribute__((aligned(VLEN)));
static float ref[N_OUTPUT * 2];

static void fill_input(void)
{
    for (uint32_t i = 0; i < N_INPUT; i++) {
        float t = (float)i / 10.0f;
        input[2*i]     = cosf(t) + 0.1f * (float)((int)(i % 17) - 8);
        input[2*i + 1] = sinf(t) + 0.1f * (float)((int)(i % 13) - 6);
    }

    for (uint32_t i = 0; i < N_TAPS; i++) {
        float x = ((float)i - N_TAPS/2) / ((float)N_TAPS/4);
        if (x == 0.0f) {
            coeffs[i] = 1.0f;
        } else {
            coeffs[i] = sinf(3.14159f * x) / (3.14159f * x);
        }
        coeffs[i] *= 0.54f - 0.46f * cosf(2.0f * 3.14159f * (float)i / (float)(N_TAPS - 1));
    }

    float sum = 0.0f;
    for (uint32_t i = 0; i < N_TAPS; i++) {
        sum += coeffs[i];
    }
    for (uint32_t i = 0; i < N_TAPS; i++) {
        coeffs[i] /= sum;
    }
}

static void generate_ref_output(void)
{
    uint32_t L = N_TAPS / M_DECIM;

    for (uint32_t k = 0; k < N_OUTPUT; k++) {
        float sum_re = 0.0f;
        float sum_im = 0.0f;

        for (uint32_t phase = 0; phase < M_DECIM; phase++) {
            for (uint32_t l = 0; l < L; l++) {
                uint32_t coeff_idx = phase + l * M_DECIM;
                uint32_t input_idx = k * M_DECIM + phase + l;

                if (input_idx < N_INPUT) {
                    float c = coeffs[coeff_idx];
                    sum_re += c * input[2 * input_idx];
                    sum_im += c * input[2 * input_idx + 1];
                }
            }
        }

        ref[2 * k]     = sum_re;
        ref[2 * k + 1] = sum_im;
    }
}

TEST(QhdspPolyphaseFirDecimComplexAf, InvalidInputs)
{
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_decim_complex_af(nullptr, output, coeffs, N_INPUT, M_DECIM, N_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_decim_complex_af(input, nullptr, coeffs, N_INPUT, M_DECIM, N_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_decim_complex_af(input, output, nullptr, N_INPUT, M_DECIM, N_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_decim_complex_af(input, output, coeffs, 0, M_DECIM, N_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_decim_complex_af(input, output, coeffs, N_INPUT, 0, N_TAPS), -1);
}

TEST(QhdspPolyphaseFirDecimComplexAf, ValidInputs)
{
    fill_input();
    generate_ref_output();

    EXPECT_EQ(qhdsp_hvx_polyphase_fir_decim_complex_af(input, output, coeffs, N_INPUT, M_DECIM, N_TAPS), 0);

    for (uint32_t i = 0; i < N_OUTPUT * 2; i++) {
        EXPECT_NEAR(output[i], ref[i], 1e-4f) << "i=" << i;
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
    std::cout << "No scalar kernel supported for qhl_polyphase_fir_decim_complex_af\n";
    return 0;
}
#endif // RUN_ON_HVX == 1
