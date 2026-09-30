/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
/**=============================================================================
@file
    test_firdecim_ah.cpp

@brief
    Accuracy test for qhdsp_firdecim_ah (scalar) function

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
#include <hexagon_cache.h>
#endif
#include "qhl_common.h"
#include "qhdsp_fir.h"
#include "qhdsp.h"

#include "test_data/coeffs/fir_coeffs_deci_h.h"

#define BLOCK_SIZE         64
#define NUM_FILT_TAPS      64
#define DECIMATION_FACTOR  2
#define NUM_BLOCKS         100
#define SNR_THRESHOLD      80.0

static int16_t    input_ref[BLOCK_SIZE + NUM_FILT_TAPS - 1];
static int16_a8_t input_asm[BLOCK_SIZE + NUM_FILT_TAPS - 1];
static int16_t    output_ref[BLOCK_SIZE / DECIMATION_FACTOR];
static int16_a8_t output_asm[BLOCK_SIZE / DECIMATION_FACTOR];
static int16_a8_t coeffs[NUM_FILT_TAPS];

static void fill_random_input(int16_t *input, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++)
        input[i] = (int16_t)(rand() % 65536 - 32768);
}

static void generate_ref_output(int16_t *in_samples, int16_t *coefs,
                                  uint32_t taps, uint32_t length,
                                  uint32_t decimator, int16_t *ref_out)
{
    static int16_t full_out[BLOCK_SIZE];
    fir_h(in_samples, coefs, taps, length, full_out);
    for (uint32_t i = 0; i < length / decimator; i++)
        ref_out[i] = full_out[i * decimator];
}

static double calculate_snr_h(int16_t *REF, int16_t *DUT, uint32_t nPoints)
{
    int16_t max_err = 0;
    for (uint32_t i = 0; i < nPoints; i++) {
        int16_t d = qhmath_abs_h(REF[i] - DUT[i]);
        if (d > max_err) max_err = d;
    }
    if (max_err != 0) return (double)((float)96.0 - (float)6.0 * ((qhmath_log2_f((float)max_err)) + (float)1.0));
    return (double)96.0;
}

TEST(FIRDecimAH, InvalidInputs)
{
    GTEST_SKIP() << "FIRDecimAH has no null-guard; no invalid input check applicable.";
}

TEST(FIRDecimAH, ValidInputs)
{
    memcpy((void *)coeffs, (const void *)fir_coeffs_12kHz_LP_64taps_h, NUM_FILT_TAPS * sizeof(int16_t));

    memset(input_ref,         0, sizeof(input_ref));
    memset((void *)input_asm, 0, sizeof(input_asm));

    double min_snr = 1000.0;

    for (int blk = 0; blk < NUM_BLOCKS; blk++) {
        fill_random_input(&input_ref[NUM_FILT_TAPS - 1], BLOCK_SIZE);
        memcpy((void *)&input_asm[NUM_FILT_TAPS - 1], &input_ref[NUM_FILT_TAPS - 1], BLOCK_SIZE * sizeof(int16_t));

#if __hexagon__
        hexagon_buffer_cleaninv((uint8_t *)input_ref, (BLOCK_SIZE + NUM_FILT_TAPS - 1) * sizeof(int16_t));
        hexagon_buffer_cleaninv((uint8_t *)coeffs,    NUM_FILT_TAPS * sizeof(int16_t));
#endif
        generate_ref_output(input_ref, (int16_t *)coeffs, NUM_FILT_TAPS,
                            BLOCK_SIZE, DECIMATION_FACTOR, output_ref);

#if __hexagon__
        hexagon_buffer_cleaninv((uint8_t *)input_asm, (BLOCK_SIZE + NUM_FILT_TAPS - 1) * sizeof(int16_t));
        hexagon_buffer_cleaninv((uint8_t *)coeffs,    NUM_FILT_TAPS * sizeof(int16_t));
#endif
        qhdsp_firdecim_ah((int16_t *)input_asm, (int16_t *)coeffs, NUM_FILT_TAPS,
                          BLOCK_SIZE, DECIMATION_FACTOR, (int16_t *)output_asm);

        double snr = calculate_snr_h(output_ref, (int16_t *)output_asm, BLOCK_SIZE / DECIMATION_FACTOR);
        if (snr < min_snr) min_snr = snr;
    }

    EXPECT_GT(min_snr, SNR_THRESHOLD) << "Low SNR between C reference and fixed-point FIR decimator";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No vector kernel supported for qhl_firdecim_ah\n";
    return 0; }
#endif // RUN_ON_HVX == 1
