/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_conv1d_af.cpp

@brief
    Accuracy test for qhdsp_hvx_conv1d_af (vector) function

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

#define VLEN   128
#define N      300
#define KSIZE  7

static float input[N + KSIZE - 1] __attribute__((aligned(VLEN)));
static float kernel[KSIZE] __attribute__((aligned(VLEN)));
static float output[N] __attribute__((aligned(VLEN)));
static float ref[N];

static void fill_input(void)
{
    for (uint32_t i = 0; i < N + KSIZE - 1; i++) {
        input[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
    }
    for (uint32_t i = 0; i < KSIZE; i++) {
        kernel[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
    }
}

static void generate_ref_output(void)
{
    for (uint32_t i = 0; i < N; i++) {
        float sum = 0.0f;
        for (uint32_t k = 0; k < KSIZE; k++) {
            sum += input[i + k] * kernel[k];
        }
        ref[i] = sum;
    }
}

TEST(QhdspConv1dAf, InvalidInputs)
{
    EXPECT_EQ(qhdsp_hvx_conv1d_af(nullptr, kernel, output, N, KSIZE), -1);
    EXPECT_EQ(qhdsp_hvx_conv1d_af(input, nullptr, output, N, KSIZE), -1);
    EXPECT_EQ(qhdsp_hvx_conv1d_af(input, kernel, nullptr, N, KSIZE), -1);
    EXPECT_EQ(qhdsp_hvx_conv1d_af(input, kernel, output, 0, KSIZE), -1);
    EXPECT_EQ(qhdsp_hvx_conv1d_af(input, kernel, output, N, 0), -1);
}

TEST(QhdspConv1dAf, ValidInputs)
{
    fill_input();
    generate_ref_output();

    EXPECT_EQ(qhdsp_hvx_conv1d_af(input, kernel, output, N, KSIZE), 0);

    for (uint32_t i = 0; i < N; i++) {
        EXPECT_LE(std::fabs(output[i] - ref[i]), 1e-5f)
            << "Index " << i << " dut=" << output[i] << " ref=" << ref[i];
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
    std::cout << "No scalar kernel supported for qhl_conv1d_af\n";
    return 0;
}
#endif // RUN_ON_HVX == 1
