/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_iir_biquad_af.cpp

@brief
    Accuracy test for qhdsp_hvx_iir_biquad_af (vector) function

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

#define VLEN 128
#define N    150  /* not a multiple of 32, to exercise tail handling */

static float input[N] __attribute__((aligned(VLEN)));
static float output[N] __attribute__((aligned(VLEN)));
static float ref[N];

static const float b0 = 0.0201f;
static const float b1 = 0.0402f;
static const float b2 = 0.0201f;
static const float a1 = -1.5610f;
static const float a2 = 0.6414f;

static void fill_input(void)
{
    for (uint32_t i = 0; i < N; i++) {
        if (i == 0) {
            input[i] = 1.0f;
        } else {
            input[i] = 0.3f * sinf(2.0f * 3.14159f * 0.1f * (float)i);
        }
    }
}

static void generate_ref_output(float *ref_state)
{
    float xn1 = ref_state[0];
    float xn2 = ref_state[1];
    float yn1 = ref_state[2];
    float yn2 = ref_state[3];

    for (uint32_t i = 0; i < N; i++) {
        float xn = input[i];
        float yn = b0 * xn + b1 * xn1 + b2 * xn2 - a1 * yn1 - a2 * yn2;
        ref[i] = yn;
        xn2 = xn1; xn1 = xn;
        yn2 = yn1; yn1 = yn;
    }

    ref_state[0] = xn1; ref_state[1] = xn2;
    ref_state[2] = yn1; ref_state[3] = yn2;
}

TEST(QhdspIirBiquadAf, InvalidInputs)
{
    float state[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    EXPECT_EQ(qhdsp_hvx_iir_biquad_af(nullptr, output, N, b0, b1, b2, a1, a2, state), -1);
    EXPECT_EQ(qhdsp_hvx_iir_biquad_af(input, nullptr, N, b0, b1, b2, a1, a2, state), -1);
    EXPECT_EQ(qhdsp_hvx_iir_biquad_af(input, output, N, b0, b1, b2, a1, a2, nullptr), -1);
    EXPECT_EQ(qhdsp_hvx_iir_biquad_af(input, output, 0, b0, b1, b2, a1, a2, state), -1);
}

TEST(QhdspIirBiquadAf, ValidInputs)
{
    fill_input();

    float dut_state[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    float ref_state[4]  = {0.0f, 0.0f, 0.0f, 0.0f};

    generate_ref_output(ref_state);

    EXPECT_EQ(qhdsp_hvx_iir_biquad_af(input, output, N, b0, b1, b2, a1, a2, dut_state), 0);

    for (uint32_t i = 0; i < N; i++) {
        EXPECT_NEAR(output[i], ref[i], 1e-5f) << "i=" << i;
    }
    for (int i = 0; i < 4; i++) {
        EXPECT_NEAR(dut_state[i], ref_state[i], 1e-5f) << "state[" << i << "]";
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
    std::cout << "No scalar kernel supported for qhl_iir_biquad_af\n";
    return 0;
}
#endif // RUN_ON_HVX == 1
