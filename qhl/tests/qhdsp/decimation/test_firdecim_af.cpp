// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//
// GTest-integrated accuracy test for qhdsp_firdecim_af
/**=============================================================================
@file
    test_firdecim_ah.cpp

@brief
    Accuracy test for qhdsp_firdecim_af (scalar) function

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
#include "qhdsp.h"
#include "test_data/coeffs/fir_coeffs_deci_f.h"

#define BLOCK_SIZE         64
#define NUM_FILT_TAPS      64
#define DECIMATION_FACTOR  2
#define NUM_BLOCKS         100
#define SNR_THRESHOLD      80.0

static float new_samples[BLOCK_SIZE];
static float delay_ref[BLOCK_SIZE + NUM_FILT_TAPS - 1];
static float output_ref[BLOCK_SIZE / DECIMATION_FACTOR];

static float input_opt[BLOCK_SIZE + NUM_FILT_TAPS - 1];
static float output_opt[BLOCK_SIZE / DECIMATION_FACTOR];

static void fill_random_input(float *input, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++)
        input[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
}

static void generate_ref_output(const float *in_samples, float *delay_line,
                                  const float *coefs, uint32_t taps,
                                  uint32_t length, uint32_t decimator,
                                  float *ref_out)
{
    qhdsp_firdecim_af(in_samples, delay_line, coefs, taps, length, decimator, ref_out);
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

TEST(FIRDecimAF, InvalidInputs)
{
    GTEST_SKIP() << "FIRDecim functions have no null-guard; no invalid input check applicable.";
}

TEST(FIRDecimAF, ValidInputs)
{
    const float *coeffs = fir_coeffs_12kHz_LP_64taps_f;

    memset(delay_ref,  0, sizeof(delay_ref));
    memset(input_opt,  0, sizeof(input_opt));

    double min_snr = 1000.0;

    for (int blk = 0; blk < NUM_BLOCKS; blk++) {
        fill_random_input(new_samples, BLOCK_SIZE);
        memcpy(&input_opt[NUM_FILT_TAPS - 1], new_samples, BLOCK_SIZE * sizeof(float));

        generate_ref_output(new_samples, delay_ref, coeffs, NUM_FILT_TAPS,
                            BLOCK_SIZE, DECIMATION_FACTOR, output_ref);

        qhdsp_firdecim_af_opt(input_opt, coeffs, NUM_FILT_TAPS,
                              BLOCK_SIZE, DECIMATION_FACTOR, output_opt);

        double snr = calculate_snr_f(output_ref, output_opt, BLOCK_SIZE / DECIMATION_FACTOR);
        if (snr < min_snr) min_snr = snr;

        memmove(input_opt, &input_opt[BLOCK_SIZE], (NUM_FILT_TAPS - 1) * sizeof(float));
    }

    EXPECT_GT(min_snr, SNR_THRESHOLD) << "Low SNR between original and optimized FIR decimator";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No vector kernel supported for qhl_firdecim_af\n";
    return 0; }
#endif // RUN_ON_HVX == 1
