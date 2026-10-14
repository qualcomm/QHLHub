// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//
// GTest-integrated accuracy test for qhdsp_iir_ah
/**=============================================================================
@file
    test_iir_ah.cpp

@brief
    Accuracy test for qhdsp_iir_ah (scalar) function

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

#include "test_data/coeffs/iir_coeffs_h.h"

#define BLOCK_SIZE    64
#define NUM_BIQUADS   5
#define NUM_BLOCKS    100
#define SNR_THRESHOLD 0.0

int16_t input_c[BLOCK_SIZE];
int16_t input_asm[BLOCK_SIZE];
int16_t output_c[BLOCK_SIZE];
int16_t output_asm[BLOCK_SIZE];

int64_t states_c  [NUM_BIQUADS][2];
int64_t states_asm[NUM_BIQUADS][2];

static void fill_random_input(int16_t *input, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++)
        input[i] = (int16_t)(rand() % 65536 - 32768);
}

static void generate_ref_output(const int16_t *input, const int16_t *coefs,
                                 int64_t *states, uint32_t num_biquads,
                                 uint32_t length, int16_t *ref_out)
{
    iir_h(input, coefs, states, num_biquads, length, ref_out);
}

static double calculate_snr_h(int16_t *REF, int16_t *DUT, uint32_t nPoints)
{
    int16_t max_err = 0;
    for (uint32_t i = 0; i < nPoints; i++)
    {
        int16_t d = qhmath_abs_h(REF[i] - DUT[i]);
        if (d > max_err) max_err = d;
    }
    if (max_err != 0) return (double)((float)96.0 - (float)6.0 * ((qhmath_log2_f((float)max_err)) + (float)1.0));
    return (double)96.0;
}

TEST(IIR_AH, InvalidInputs)
{
    GTEST_SKIP() << "IIR_AH has no null-guard; no invalid input check applicable.";
}

TEST(IIR_AH, ValidInputs)
{
    const int16_t *coeffs = *iir_coeffs_2kHz_LP_h;

    memset(states_c,   0, sizeof(states_c));
    memset(states_asm, 0, sizeof(states_asm));

    double min_snr = 1000.0;

    for (int blk = 0; blk < NUM_BLOCKS; blk++)
    {
        fill_random_input(input_c, BLOCK_SIZE);
        memcpy(input_asm, input_c, BLOCK_SIZE * sizeof(int16_t));

#if __hexagon__
        hexagon_buffer_cleaninv((uint8_t *)input_c,   BLOCK_SIZE * sizeof(int16_t));
#endif
        generate_ref_output(input_c, coeffs, *states_c, NUM_BIQUADS, BLOCK_SIZE, output_c);

#if __hexagon__
        hexagon_buffer_cleaninv((uint8_t *)input_asm, BLOCK_SIZE * sizeof(int16_t));
#endif
        qhdsp_iir_ah(input_asm, coeffs, *states_asm, NUM_BIQUADS, BLOCK_SIZE, output_asm);

        double snr = calculate_snr_h(output_c, output_asm, BLOCK_SIZE);
        if (snr < min_snr) min_snr = snr;
    }

    EXPECT_GT(min_snr, SNR_THRESHOLD) << "Low SNR between C and ASM IIR_AH";
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No vector kernel supported for qhl_iir_ah\n";
    return 0; }
#endif // RUN_ON_HVX == 1
