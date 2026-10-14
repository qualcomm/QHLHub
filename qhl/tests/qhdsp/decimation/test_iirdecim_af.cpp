// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//
// GTest-integrated accuracy test for qhdsp_iirdecim_ah
/**=============================================================================
@file
    test_iirdecim_ah.cpp

@brief
    Accuracy test for qhdsp_iirdecim_ah (scalar) function

Copyright (c) 2021 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <iostream>
#include <gtest/gtest.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#if (RUN_ON_HVX != 1)
#if __hexagon__
#include <qhmath.h>
#include <qhcomplex.h>
#endif
#include "qhl_common.h"
#include "qhdsp_iir.h"
#include "qhdsp.h"
#include "test_data/coeffs/iir_coeffs_deci_f.h"

#define BLOCK_SIZE         64
#define NUM_BIQUADS        5
#define DECIMATION_FACTOR  2
#define NUM_BLOCKS         100
#define SNR_THRESHOLD      80.0

float input_ref[BLOCK_SIZE];
float input_asm[BLOCK_SIZE];
float output_ref[BLOCK_SIZE / DECIMATION_FACTOR];
float output_asm[BLOCK_SIZE / DECIMATION_FACTOR];

float                             states_ref[NUM_BIQUADS][2];
float __attribute__((aligned(8))) states_asm[NUM_BIQUADS][2];

static void fill_random_input(float *input, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++)
        input[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
}

static void generate_ref_output(const float *input, const float *coefs,
                                  float *states, uint32_t num_biquads,
                                  uint32_t length, uint32_t decimator,
                                  float *ref_out)
{
    static float full_out[BLOCK_SIZE];
    iir_f(input, coefs, states, num_biquads, length, full_out);
    for (uint32_t i = 0; i < length / decimator; i++)
        ref_out[i] = full_out[i * decimator];
}

static double calculate_snr_f(const float *REF, const float *DUT, uint32_t nPoints)
{
    double err = 0.0, sig = 0.0;
    for (uint32_t i = 0; i < nPoints; i++) {
        sig += (double)REF[i] * (double)REF[i];
        double d = (double)REF[i] - (double)DUT[i];
        err += d * d;
    }
    return (err > 0.0) ? (10.0 * log10(sig / err)) : 1000.0;
}

TEST(IIRDecimAF, InvalidInputs)
{
    GTEST_SKIP() << "IIRDecimAF has no null-guard; no invalid input check applicable.";
}

TEST(IIRDecimAF, ValidInputs)
{
    const float *coeffs = *iir_coeffs_12kHz_LP_f;

    memset(states_ref, 0, sizeof(states_ref));
    memset(states_asm, 0, sizeof(states_asm));

    double min_snr = 1000.0;

    for (int blk = 0; blk < NUM_BLOCKS; blk++) {
        fill_random_input(input_ref, BLOCK_SIZE);
        memcpy(input_asm, input_ref, BLOCK_SIZE * sizeof(float));

        generate_ref_output(input_ref, coeffs, *states_ref, NUM_BIQUADS,
                            BLOCK_SIZE, DECIMATION_FACTOR, output_ref);

        qhdsp_iirdecim_af(input_asm, (float *)coeffs, *states_asm, NUM_BIQUADS,
                          BLOCK_SIZE, DECIMATION_FACTOR, output_asm);

        double snr = calculate_snr_f(output_ref, output_asm, BLOCK_SIZE / DECIMATION_FACTOR);
        if (snr < min_snr) min_snr = snr;
    }

    EXPECT_GT(min_snr, SNR_THRESHOLD) << "Low SNR between C reference and IIR decimator";
}
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No vector kernel supported for qhl_iirdecim_af\n";
    return 0; }
#endif // RUN_ON_HVX == 1
