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
#include <hexagon_cache.h>
#endif
#include "qhl_common.h"
#include "qhdsp_iir.h"
#include "qhdsp.h"

#include "test_data/coeffs/iir_coeffs_deci_h.h"

#define BLOCK_SIZE         64
#define NUM_BIQUADS        5
#define DECIMATION_FACTOR  2
#define NUM_BLOCKS         100
#define SNR_THRESHOLD      80.0

int16_t input_ref[BLOCK_SIZE];
int16_t input_asm[BLOCK_SIZE];
int16_t output_ref[BLOCK_SIZE / DECIMATION_FACTOR];
int16_t output_asm[BLOCK_SIZE / DECIMATION_FACTOR];

int64_t states_ref[NUM_BIQUADS][2];
int64_t states_asm[NUM_BIQUADS][2];

static void fill_random_input(int16_t *input, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++)
        input[i] = (int16_t)(rand() % 65536 - 32768);
}

static void generate_ref_output(const int16_t *input, const int16_t *coefs,
                                  int64_t *states, uint32_t num_biquads,
                                  uint32_t length, uint32_t decimator,
                                  int16_t *ref_out)
{
    static int16_t full_out[BLOCK_SIZE];
    iir_h(input, coefs, states, num_biquads, length, full_out);
    for (uint32_t i = 0; i < length / decimator; i++)
        ref_out[i] = full_out[i * decimator];
}

static double calculate_snr_h(int16_t *REF, int16_t *DUT, uint32_t nPoints)
{
    int16_t max_err = 0;
    for (uint32_t i = 0; i < nPoints; i++) {
        int16_t e = qhmath_abs_h(REF[i] - DUT[i]);
        if (e > max_err) max_err = e;
    }
    if (max_err != 0) return (double)((float)96.0 - (float)6.0 * ((qhmath_log2_f((float)max_err)) + (float)1.0));
    return (double)96.0;
}

TEST(IIRDecimAH, InvalidInputs)
{
    GTEST_SKIP() << "IIRDecimAH has no null-guard; no invalid input check applicable.";
}

TEST(IIRDecimAH, ValidInputs)
{
    const int16_t *coeffs = *iir_coeffs_12kHz_LP_h;

    memset(states_ref, 0, sizeof(states_ref));
    memset(states_asm, 0, sizeof(states_asm));

    double min_snr = 1000.0;

    for (int blk = 0; blk < NUM_BLOCKS; blk++) {
        fill_random_input(input_ref, BLOCK_SIZE);
        memcpy(input_asm, input_ref, BLOCK_SIZE * sizeof(int16_t));

#if __hexagon__
        hexagon_buffer_cleaninv((uint8_t *)input_ref, BLOCK_SIZE * sizeof(int16_t));
#endif
        generate_ref_output(input_ref, coeffs, *states_ref, NUM_BIQUADS,
                            BLOCK_SIZE, DECIMATION_FACTOR, output_ref);

#if __hexagon__
        hexagon_buffer_cleaninv((uint8_t *)input_asm, BLOCK_SIZE * sizeof(int16_t));
#endif
        qhdsp_iirdecim_ah(input_asm, (int16_t *)coeffs, *states_asm, NUM_BIQUADS,
                          BLOCK_SIZE, DECIMATION_FACTOR, output_asm);

        double snr = calculate_snr_h(output_ref, output_asm, BLOCK_SIZE / DECIMATION_FACTOR);
        if (snr < min_snr) min_snr = snr;
    }

    EXPECT_GT(min_snr, SNR_THRESHOLD) << "Low SNR between C reference and fixed-point IIR decimator";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No vector kernel supported for qhl_iirdecim_ah\n";
    return 0; }
#endif // RUN_ON_HVX == 1
