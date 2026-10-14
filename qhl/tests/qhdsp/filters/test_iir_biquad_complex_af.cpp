/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_iir_biquad_complex_af.cpp

@brief
    Accuracy test for qhdsp_hvx_iir_biquad_complex_af (vector) function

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

#define VLEN         128
#define N            100
#define NUM_CHANNELS 16

static float input[N * NUM_CHANNELS * 2] __attribute__((aligned(VLEN)));
static float output[N * NUM_CHANNELS * 2] __attribute__((aligned(VLEN)));
static float ref[N * NUM_CHANNELS * 2];

static const float b0_r = 0.25f, b0_i = 0.0f;
static const float b1_r = 0.5f,  b1_i = 0.0f;
static const float b2_r = 0.25f, b2_i = 0.0f;
static const float a1_r = -0.5f, a1_i = 0.0f;
static const float a2_r = 0.1f,  a2_i = 0.0f;

static void fill_input(void)
{
    for (uint32_t i = 0; i < N; i++) {
        for (uint32_t ch = 0; ch < NUM_CHANNELS; ch++) {
            uint32_t idx = i * NUM_CHANNELS * 2 + ch * 2;
            input[idx]     = 0.1f * sinf(0.1f * (float)i + 0.2f * (float)ch);
            input[idx + 1] = 0.1f * cosf(0.1f * (float)i + 0.2f * (float)ch);
        }
    }
}

static void generate_ref_output(float *ref_states)
{
    for (uint32_t ch = 0; ch < NUM_CHANNELS; ch++) {
        float w1_r = ref_states[ch*2 + 0];
        float w1_i = ref_states[ch*2 + 1];
        float w2_r = ref_states[32 + ch*2 + 0];
        float w2_i = ref_states[32 + ch*2 + 1];

        for (uint32_t i = 0; i < N; i++) {
            uint32_t idx = i * 32 + ch * 2;
            float x_r = input[idx];
            float x_i = input[idx + 1];

            float y_r = b0_r * x_r - b0_i * x_i + w1_r;
            float y_i = b0_r * x_i + b0_i * x_r + w1_i;

            float new_w1_r = (b1_r * x_r - b1_i * x_i) - (a1_r * y_r - a1_i * y_i) + w2_r;
            float new_w1_i = (b1_r * x_i + b1_i * x_r) - (a1_r * y_i + a1_i * y_r) + w2_i;

            float new_w2_r = (b2_r * x_r - b2_i * x_i) - (a2_r * y_r - a2_i * y_i);
            float new_w2_i = (b2_r * x_i + b2_i * x_r) - (a2_r * y_i + a2_i * y_r);

            ref[idx] = y_r;
            ref[idx + 1] = y_i;

            w1_r = new_w1_r; w1_i = new_w1_i;
            w2_r = new_w2_r; w2_i = new_w2_i;
        }

        ref_states[ch*2 + 0] = w1_r;
        ref_states[ch*2 + 1] = w1_i;
        ref_states[32 + ch*2 + 0] = w2_r;
        ref_states[32 + ch*2 + 1] = w2_i;
    }
}

TEST(QhdspIirBiquadComplexAf, InvalidInputs)
{
    float state[64] __attribute__((aligned(VLEN))) = {0.0f};
    EXPECT_EQ(qhdsp_hvx_iir_biquad_complex_af(nullptr, output, N, b0_r, b0_i, b1_r, b1_i, b2_r, b2_i, a1_r, a1_i, a2_r, a2_i, state), -1);
    EXPECT_EQ(qhdsp_hvx_iir_biquad_complex_af(input, nullptr, N, b0_r, b0_i, b1_r, b1_i, b2_r, b2_i, a1_r, a1_i, a2_r, a2_i, state), -1);
    EXPECT_EQ(qhdsp_hvx_iir_biquad_complex_af(input, output, N, b0_r, b0_i, b1_r, b1_i, b2_r, b2_i, a1_r, a1_i, a2_r, a2_i, nullptr), -1);
    EXPECT_EQ(qhdsp_hvx_iir_biquad_complex_af(input, output, 0, b0_r, b0_i, b1_r, b1_i, b2_r, b2_i, a1_r, a1_i, a2_r, a2_i, state), -1);
}

TEST(QhdspIirBiquadComplexAf, ValidInputs)
{
    fill_input();

    float dut_state[64] __attribute__((aligned(VLEN))) = {0.0f};
    float ref_state[64] = {0.0f};

    generate_ref_output(ref_state);

    EXPECT_EQ(qhdsp_hvx_iir_biquad_complex_af(input, output, N, b0_r, b0_i, b1_r, b1_i, b2_r, b2_i, a1_r, a1_i, a2_r, a2_i, dut_state), 0);

    for (uint32_t i = 0; i < N * NUM_CHANNELS * 2; i++) {
        EXPECT_NEAR(output[i], ref[i], 1e-4f) << "i=" << i;
    }
    for (int i = 0; i < 64; i++) {
        EXPECT_NEAR(dut_state[i], ref_state[i], 1e-4f) << "state[" << i << "]";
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
    std::cout << "No scalar kernel supported for qhl_iir_biquad_complex_af\n";
    return 0;
}
#endif // RUN_ON_HVX == 1
