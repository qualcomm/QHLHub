/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_cross_corr_af.cpp

@brief
    Accuracy test for qhdsp_hvx_cross_corr_af (vector) function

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

#define VLEN     128
#define N        200
#define MAX_LAG  50

static float a[N] __attribute__((aligned(VLEN)));
static float b[N + MAX_LAG] __attribute__((aligned(VLEN)));
static float result[MAX_LAG + 1] __attribute__((aligned(VLEN)));
static float ref[MAX_LAG + 1];

static void fill_input(void)
{
    for (uint32_t i = 0; i < N; i++) {
        a[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
    }
    for (uint32_t i = 0; i < N + MAX_LAG; i++) {
        b[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
    }
}

static void generate_ref_output(void)
{
    for (uint32_t lag = 0; lag <= MAX_LAG; lag++) {
        float sum = 0.0f;
        for (uint32_t i = 0; i < N - lag; i++) {
            sum += a[i] * b[i + lag];
        }
        ref[lag] = sum;
    }
}

TEST(QhdspCrossCorrAf, InvalidInputs)
{
    EXPECT_EQ(qhdsp_hvx_cross_corr_af(nullptr, b, result, N, MAX_LAG), -1);
    EXPECT_EQ(qhdsp_hvx_cross_corr_af(a, nullptr, result, N, MAX_LAG), -1);
    EXPECT_EQ(qhdsp_hvx_cross_corr_af(a, b, nullptr, N, MAX_LAG), -1);
    EXPECT_EQ(qhdsp_hvx_cross_corr_af(a, b, result, 0, MAX_LAG), -1);
}

TEST(QhdspCrossCorrAf, ValidInputs)
{
    fill_input();
    generate_ref_output();

    EXPECT_EQ(qhdsp_hvx_cross_corr_af(a, b, result, N, MAX_LAG), 0);

    for (uint32_t lag = 0; lag <= MAX_LAG; lag++) {
        float abs_diff = std::fabs(result[lag] - ref[lag]);
        float rel_diff = abs_diff / (std::fabs(ref[lag]) + 1e-6f);
        EXPECT_TRUE(abs_diff <= 1e-3f || rel_diff <= 1e-3f)
            << "lag=" << lag << " dut=" << result[lag] << " ref=" << ref[lag];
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
    std::cout << "No scalar kernel supported for qhl_cross_corr_af\n";
    return 0;
}
#endif // RUN_ON_HVX == 1
