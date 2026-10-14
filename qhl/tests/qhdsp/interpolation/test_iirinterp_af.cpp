/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_iirinterp_af.cpp

@brief
    Accuracy test for qhdsp_iirinterp_af (scalar) function

=============================================================================**/
#include <gtest/gtest.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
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

#include "test_data/coeffs/iir_coeffs_interp_f.h"

#define BLOCK_SIZE            64
#define NUM_BIQUADS           5
#define INTERPOLATION_FACTOR  2
#define NUM_BLOCKS            100
#define SNR_THRESHOLD         80.0

float input_ref[BLOCK_SIZE];
float input_asm[BLOCK_SIZE];
float output_ref[BLOCK_SIZE * INTERPOLATION_FACTOR];
float output_asm[BLOCK_SIZE * INTERPOLATION_FACTOR];

float                             states_ref[NUM_BIQUADS][2];
float __attribute__((aligned(8))) states_asm[NUM_BIQUADS][2];

static void fill_random_input(float *input, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++)
        input[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
}

static void generate_ref_output(const float *input, const float *coefs,
                                  float *states, uint32_t num_biquads,
                                  uint32_t length, uint32_t interp,
                                  float *ref_out)
{
    static float upsampled[BLOCK_SIZE * INTERPOLATION_FACTOR];
    for (uint32_t i = 0; i < length; i++) {
        upsampled[i * interp] = input[i];
        for (uint32_t j = 1; j < interp; j++)
            upsampled[i * interp + j] = 0.0f;
    }
    iir_f(upsampled, coefs, states, num_biquads, length * interp, ref_out);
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

TEST(IIRInterpAF, InvalidInputs)
{
    GTEST_SKIP() << "IIRInterpAF has no null-guard; no invalid input check applicable.";
}

TEST(IIRInterpAF, ValidInputs)
{
    const float *coeffs = *iir_coeffs_24kHz_LP_f;

    memset(states_ref, 0, sizeof(states_ref));
    memset(states_asm, 0, sizeof(states_asm));

    double min_snr = 1000.0;

    for (int blk = 0; blk < NUM_BLOCKS; blk++) {
        fill_random_input(input_ref, BLOCK_SIZE);
        memcpy(input_asm, input_ref, BLOCK_SIZE * sizeof(float));

#if __hexagon__
        hexagon_buffer_cleaninv((uint8_t *)input_ref, BLOCK_SIZE * sizeof(float));
#endif
        generate_ref_output(input_ref, coeffs, *states_ref, NUM_BIQUADS,
                            BLOCK_SIZE, INTERPOLATION_FACTOR, output_ref);

#if __hexagon__
        hexagon_buffer_cleaninv((uint8_t *)input_asm, BLOCK_SIZE * sizeof(float));
#endif
        qhdsp_iirinterp_af(input_asm, (float *)coeffs, *states_asm, NUM_BIQUADS,
                           BLOCK_SIZE, INTERPOLATION_FACTOR, output_asm);

        double snr = calculate_snr_f(output_ref, output_asm, BLOCK_SIZE * INTERPOLATION_FACTOR);
        if (snr < min_snr) min_snr = snr;
    }

    EXPECT_GT(min_snr, SNR_THRESHOLD) << "Low SNR between C reference and float IIR interpolator";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { 
    std::cout<<"No vector kernel supported for qhl_iirinterp_af\n";
    return 0; }
#endif // RUN_ON_HVX == 1
