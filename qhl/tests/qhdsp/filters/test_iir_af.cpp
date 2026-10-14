// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//
// GTest-integrated accuracy test for qhdsp_iir_af
/**=============================================================================
@file
    test_iir_af.cpp

@brief
    Accuracy test for qhdsp_iir_af (scalar) function

Copyright (c) 2021 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <iostream>
#include <gtest/gtest.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#if (RUN_ON_HVX != 1)
#include <gtest/gtest.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdint.h>

#if __hexagon__
#include <qhmath.h>
#include <qhcomplex.h>
#include <hexagon_cache.h>
#endif

#include "qhdsp_iir.h"
#include "qhdsp.h"
#include "test_data/coeffs/iir_coeffs_f.h"

#define BLOCK_SIZE   64
#define NUM_BIQUADS  5
#define NUM_BLOCKS   100
#define SNR_THRESHOLD 0.0

float input_c[BLOCK_SIZE];
float input_asm[BLOCK_SIZE];
float output_c[BLOCK_SIZE];
float output_asm[BLOCK_SIZE];

/* states persist across blocks — maintained separately for each path */
float                         states_c  [NUM_BIQUADS][2];
float __attribute__((aligned(8))) states_asm[NUM_BIQUADS][2];

static void fill_random_input(float *input, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++)
        input[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
}

static void generate_ref_output(const float *input, float *coeffs,
                                  float *states, int num_biquads,
                                  int block_size, float *ref_out)
{
    iir_f(input, coeffs, states, num_biquads, block_size, ref_out);
}

static double calc_snr(const float *ref, const float *dut, uint32_t nPoints)
{
    double sig = 0.0, err = 0.0;
    for (uint32_t i = 0; i < nPoints; i++) {
        sig += (double)ref[i] * (double)ref[i];
        double d = (double)ref[i] - (double)dut[i];
        err += d * d;
    }
    return (err > 0.0) ? (10.0 * log10(sig / err)) : 1000.0;
}

TEST(IIR_AF, InvalidInputs)
{
    GTEST_SKIP() << "IIR functions return void with no null-guard; no invalid input check applicable.";
}

TEST(IIR_AF, ValidInputs)
{
    float *coeffs = *iir_coeffs_2kHz_LP_f;

    memset(states_c,   0, sizeof(states_c));
    memset(states_asm, 0, sizeof(states_asm));

    double min_snr = 1000.0;

    for (int blk = 0; blk < NUM_BLOCKS; blk++) {
        fill_random_input(input_c, BLOCK_SIZE);
        memcpy(input_asm, input_c, BLOCK_SIZE * sizeof(float));

#if __hexagon__
        hexagon_buffer_cleaninv((uint8_t *)input_c, BLOCK_SIZE * sizeof(float));
#endif
        generate_ref_output(input_c, coeffs, *states_c, NUM_BIQUADS, BLOCK_SIZE, output_c);

#if __hexagon__
        hexagon_buffer_cleaninv((uint8_t *)input_asm, BLOCK_SIZE * sizeof(float));
#endif
        qhdsp_iir_af(input_asm, coeffs, *states_asm, NUM_BIQUADS, BLOCK_SIZE, output_asm);

        double snr = calc_snr(output_c, output_asm, BLOCK_SIZE);
        if (snr < min_snr) min_snr = snr;
    }

    EXPECT_GT(min_snr, SNR_THRESHOLD) << "Low SNR between C and ASM IIR";
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No vector kernel supported for qhl_iir_af\n";
    return 0; }
#endif // RUN_ON_HVX == 1
