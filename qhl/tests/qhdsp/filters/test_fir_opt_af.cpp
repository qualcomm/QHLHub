// Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
// SPDX-License-Identifier: BSD-3-Clause-Clear
//
// GTest-integrated accuracy test for qhdsp_fir_opt_af
/**=============================================================================
@file
    test_fir_opt_af.cpp

@brief
    Accuracy test for qhdsp_fir_opt_af (scalar) function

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

#include "qhdsp_fir.h"
#include "qhdsp.h"
#include "test_data/coeffs/fir_coeffs_f.h"

#define BLOCK_SIZE     64
#define NUM_FILT_TAPS  64
#define NUM_BLOCKS     100
#define SNR_THRESHOLD  0.0

float  input_c[BLOCK_SIZE];
float  delay_c[NUM_FILT_TAPS];
float  output_c[BLOCK_SIZE];
/* opt ASM input: history (NUM_FILT_TAPS-1 prior samples) prepended to block */
float  input_asm[BLOCK_SIZE + NUM_FILT_TAPS - 1];
float  __attribute__((aligned(8))) output_asm[BLOCK_SIZE];

static void fill_random_input(float *input, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++)
        input[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
}

static void generate_ref_output(const float *input, float *delay_line,
                                  const float *coeffs, int num_taps,
                                  int block_size, float *ref_out)
{
    fir_f(input, delay_line, coeffs, num_taps, block_size, ref_out);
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

TEST(FIR_Opt_AF, InvalidInputs)
{
    GTEST_SKIP() << "FIR functions return void with no null-guard; no invalid input check applicable.";
}

TEST(FIR_Opt_AF, ValidInputs)
{
    const float *coeffs = fir_coeffs_2kHz_LP_64taps_f;

    memset(delay_c,   0, sizeof(delay_c));
    memset(input_asm, 0, sizeof(input_asm));

    double min_snr = 1000.0;

    for (int blk = 0; blk < NUM_BLOCKS; blk++) {
        fill_random_input(input_c, BLOCK_SIZE);
        /* copy new block into the tail of the history buffer */
        memcpy(&input_asm[NUM_FILT_TAPS - 1], input_c, BLOCK_SIZE * sizeof(float));

#if __hexagon__
        hexagon_buffer_cleaninv((uint8_t *)input_c,   BLOCK_SIZE    * sizeof(float));
        hexagon_buffer_cleaninv((uint8_t *)coeffs,    NUM_FILT_TAPS * sizeof(float));
#endif
        generate_ref_output(input_c, delay_c, coeffs, NUM_FILT_TAPS, BLOCK_SIZE, output_c);

#if __hexagon__
        hexagon_buffer_cleaninv((uint8_t *)input_asm,
                                (BLOCK_SIZE + NUM_FILT_TAPS - 1) * sizeof(float));
        hexagon_buffer_cleaninv((uint8_t *)coeffs,    NUM_FILT_TAPS * sizeof(float));
#endif
        qhdsp_fir_af_asm_opt(input_asm, coeffs, output_asm, NUM_FILT_TAPS, BLOCK_SIZE);

        double snr = calc_snr(output_c, output_asm, BLOCK_SIZE);
        if (snr < min_snr) min_snr = snr;

        /* slide history: move last NUM_FILT_TAPS-1 samples of input_asm to front */
        memmove(input_asm, &input_asm[BLOCK_SIZE],
                (NUM_FILT_TAPS - 1) * sizeof(float));
    }

    EXPECT_GT(min_snr, SNR_THRESHOLD) << "Low SNR between C and ASM-Opt FIR";
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No vector kernel supported for qhl_fir_opt_af\n";
    return 0; }
#endif // RUN_ON_HVX == 1
