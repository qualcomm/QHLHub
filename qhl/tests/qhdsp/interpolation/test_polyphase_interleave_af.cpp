/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_polyphase_interleave_af.cpp

@brief
    Accuracy test for qhdsp_hvx_polyphase_interleave_af (vector) function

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
#define LENGTH   300
#define L_FACTOR 4

static float phase_grouped[LENGTH] __attribute__((aligned(VLEN)));
static float interleaved[LENGTH] __attribute__((aligned(VLEN)));

static void fill_input(void)
{
    for (uint32_t i = 0; i < LENGTH; i++) {
        phase_grouped[i] = sinf(0.1f * (float)i) + 0.01f * (float)i;
    }
}

TEST(QhdspPolyphaseInterleaveAf, InvalidInputs)
{
    EXPECT_EQ(qhdsp_hvx_polyphase_interleave_af(nullptr, interleaved, LENGTH, L_FACTOR), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_interleave_af(phase_grouped, nullptr, LENGTH, L_FACTOR), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_interleave_af(phase_grouped, interleaved, 0, L_FACTOR), -1);
    EXPECT_EQ(qhdsp_hvx_polyphase_interleave_af(phase_grouped, interleaved, LENGTH, 0), -1);
}

TEST(QhdspPolyphaseInterleaveAf, ValidInputs)
{
    fill_input();

    EXPECT_EQ(qhdsp_hvx_polyphase_interleave_af(phase_grouped, interleaved, LENGTH, L_FACTOR), 0);

    for (uint32_t i = 0; i < LENGTH; i++) {
        EXPECT_NEAR(interleaved[i], phase_grouped[i], 1e-6f) << "i=" << i;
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
    std::cout << "No scalar kernel supported for qhl_polyphase_interleave_af\n";
    return 0;
}
#endif // RUN_ON_HVX == 1
