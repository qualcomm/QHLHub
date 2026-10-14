/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_polyphase_fir_decim_af.cpp

@brief
    Accuracy test for qhdsp_hvx_polyphase_fir_decim_af (vector) function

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
#define M_DECIM    4
#define P_BRANCHES 4
#define N_TAPS     16
#define INPUT_LEN  256
#define OUTPUT_LEN (INPUT_LEN / M_DECIM)

static float input[INPUT_LEN] __attribute__((aligned(VLEN)));
static float coeffs[P_BRANCHES * N_TAPS] __attribute__((aligned(VLEN)));
static float output[OUTPUT_LEN] __attribute__((aligned(VLEN)));
static float ref[OUTPUT_LEN];

static void fill_input(void)
{
    for (uint32_t i = 0; i < INPUT_LEN; i++) {
        input[i] = sinf(2.0f * 3.14159f * (float)i / 32.0f) + 0.1f * (float)((int)(i % 17) - 8);
    }

    for (uint32_t p = 0; p < P_BRANCHES; p++) {
        for (uint32_t n = 0; n < N_TAPS; n++) {
            float t = (float)n - (N_TAPS - 1) / 2.0f;
            float hamming = 0.54f - 0.46f * cosf(2.0f * 3.14159f * (float)n / (float)(N_TAPS - 1));
            float sinc_val = (t == 0.0f) ? 1.0f : sinf(3.14159f * t / 4.0f) / (3.14159f * t / 4.0f);
            coeffs[p * N_TAPS + n] = hamming * sinc_val / 4.0f;
        }
    }
}

static void generate_ref_output(void)
{
    for (uint32_t out_idx = 0; out_idx < OUTPUT_LEN; out_idx++) {
        uint32_t base_idx = out_idx * M_DECIM;
        float acc = 0.0f;

        for (uint32_t p = 0; p < P_BRANCHES; p++) {
            uint32_t input_idx = base_idx + p;
            if (input_idx >= INPUT_LEN) continue;

            const float *branch_coeffs = coeffs + p * N_TAPS;
            for (uint32_t n = 0; n < N_TAPS; n++) {
                uint32_t idx = input_idx + n * M_DECIM;
                if (idx < INPUT_LEN) {
                    acc += input[idx] * branch_coeffs[n];
                }
            }
        }

        ref[out_idx] = acc;
    }
}

TEST(QhdspPolyphaseFirDecimAf, InvalidInputs)
{
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_decim_af(nullptr, output, coeffs, INPUT_LEN, M_DECIM, P_BRANCHES, N_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_decim_af(input, nullptr, coeffs, INPUT_LEN, M_DECIM, P_BRANCHES, N_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_decim_af(input, output, nullptr, INPUT_LEN, M_DECIM, P_BRANCHES, N_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_decim_af(input, output, coeffs, 0, M_DECIM, P_BRANCHES, N_TAPS), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_fir_decim_af(input, output, coeffs, INPUT_LEN, 0, P_BRANCHES, N_TAPS), -1);
}

TEST(QhdspPolyphaseFirDecimAf, ValidInputs)
{
    fill_input();
    generate_ref_output();

    EXPECT_EQ(qhdsp_hvx_polyphase_fir_decim_af(input, output, coeffs, INPUT_LEN, M_DECIM, P_BRANCHES, N_TAPS), 0);

    for (uint32_t i = 0; i < OUTPUT_LEN; i++) {
        float abs_diff = std::fabs(output[i] - ref[i]);
        float rel_diff = abs_diff / (std::fabs(ref[i]) + 1e-6f);
        EXPECT_TRUE(abs_diff <= 1e-4f || rel_diff <= 1e-4f)
            << "i=" << i << " dut=" << output[i] << " ref=" << ref[i];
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
    std::cout << "No scalar kernel supported for qhl_polyphase_fir_decim_af\n";
    return 0;
}
#endif // RUN_ON_HVX == 1
