/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_polyphase_fir_interp_af.cpp

@brief
    Accuracy test for qhdsp_hvx_polyphase_fir_interp_af (vector) function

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

#define VLEN       128
#define INPUT_LEN  100
#define L_FACTOR   4
#define N_TAPS     64
#define OUTPUT_LEN (INPUT_LEN * L_FACTOR)

static float input[INPUT_LEN] __attribute__((aligned(VLEN)));
static float coeffs[N_TAPS] __attribute__((aligned(VLEN)));
static float output[OUTPUT_LEN] __attribute__((aligned(VLEN)));
static float ref[OUTPUT_LEN];

static void fill_input(void)
{
    for (uint32_t i = 0; i < INPUT_LEN; i++) {
        input[i] = sinf(2.0f * 3.14159f * (float)i / 20.0f) + 0.1f * (float)((int)(i % 10) - 5);
    }

    uint32_t taps_per_phase = N_TAPS / L_FACTOR;
    float cutoff = 0.8f / (float)L_FACTOR;

    for (uint32_t phase = 0; phase < L_FACTOR; phase++) {
        for (uint32_t k = 0; k < taps_per_phase; k++) {
            uint32_t tap_idx = phase * taps_per_phase + k;
            int n = (int)tap_idx - (int)N_TAPS / 2;

            float sinc_val;
            if (n == 0) {
                sinc_val = 2.0f * cutoff;
            } else {
                float x = 2.0f * 3.14159f * cutoff * (float)n;
                sinc_val = sinf(x) / x;
            }

            float window = 0.54f - 0.46f * cosf(2.0f * 3.14159f * (float)tap_idx / (float)(N_TAPS - 1));
            coeffs[tap_idx] = sinc_val * window;
        }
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
    uint32_t taps_per_phase = N_TAPS / L_FACTOR;

    for (uint32_t n = 0; n < OUTPUT_LEN; n++) {
        uint32_t phase     = n % L_FACTOR;
        uint32_t in_offset = n / L_FACTOR;
        const float *phase_coeffs = coeffs + phase * taps_per_phase;
        float acc = 0.0f;

        for (uint32_t k = 0; k < taps_per_phase; k++) {
            uint32_t idx = in_offset + k;
            if (idx < INPUT_LEN) {
                acc += input[idx] * phase_coeffs[k];
            }
        }

        ref[n] = acc;
    }
}

TEST(QhdspPolyphaseFirInterpAf, InvalidInputs)
{
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_interp_af(nullptr, output, coeffs, INPUT_LEN, L_FACTOR, N_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_interp_af(input, nullptr, coeffs, INPUT_LEN, L_FACTOR, N_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_interp_af(input, output, nullptr, INPUT_LEN, L_FACTOR, N_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_interp_af(input, output, coeffs, 0, L_FACTOR, N_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_interp_af(input, output, coeffs, INPUT_LEN, 0, N_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_interp_af(input, output, coeffs, INPUT_LEN, L_FACTOR, 0), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_interp_af(input, output, coeffs, INPUT_LEN, L_FACTOR, N_TAPS + 1), -1);
}

TEST(QhdspPolyphaseFirInterpAf, ValidInputs)
{
    fill_input();
    generate_ref_output();

    EXPECT_EQ(qhdsp_hvx_polyphase_fir_interp_af(input, output, coeffs, INPUT_LEN, L_FACTOR, N_TAPS), 0);

    for (uint32_t i = 0; i < OUTPUT_LEN; i++) {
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
    std::cout << "No scalar kernel supported for qhl_polyphase_fir_interp_af\n";
    return 0;
}
#endif // RUN_ON_HVX == 1
