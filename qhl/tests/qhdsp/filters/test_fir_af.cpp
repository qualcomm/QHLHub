/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_fir_af.cpp

@brief
    Accuracy test for qhdsp_hvx_bkfir_af (vector) and 
    qhdsp_fir_af (scalar) function

=============================================================================**/
#include <iostream>
#include <gtest/gtest.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#if (RUN_ON_HVX == 1)
#include "qhdsp_hvx.h"
#else
#include "qhdsp_fir.h"
#include "qhdsp.h"
#include "test_data/coeffs/fir_coeffs_f.h"
#endif
#define VLEN 128
#define TAPS 64
#define LENGTH 512

static float input[LENGTH + TAPS]      __attribute__((aligned(VLEN)));
static float coefs[TAPS]                __attribute__((aligned(VLEN)));
static float output[LENGTH]             __attribute__((aligned(VLEN)));
static float ref[LENGTH]                __attribute__((aligned(VLEN)));
#if (RUN_ON_HVX != 1)
static float delay_line[LENGTH + TAPS]  __attribute__((aligned(VLEN)));
#endif

static int32_t qhl_fir_af(const float *input, const float *coefs,
                       uint32_t taps, uint32_t length, float *output)
{
#if (RUN_ON_HVX == 1)
    return qhdsp_hvx_bkfir_af(input, coefs, taps, length, output);
#else
    return qhdsp_fir_af(input, delay_line, coefs, taps, length, output);
#endif
}

static void bkfir_ref(const float *x, const float *h, float *y)
{
    for (uint32_t i = 0; i < LENGTH; i++) {
        float sum = 0.0f;
        for (uint32_t j = 0; j < TAPS; j++)
            sum += h[j] * x[i + j];
        y[i] = sum;
    }
}

static void run_accuracy(void)
{
    for (uint32_t i = 0; i < LENGTH + TAPS; i++)
        input[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
    #if (RUN_ON_HVX == 1)
    for (uint32_t i = 0; i < TAPS; i++)
        coefs[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
    #else
    memcpy((void *)coefs, (const void *)fir_coeffs_2kHz_LP_64taps_f, TAPS * sizeof(float));
    //Zero-pad initial FIR history and delay line
    memset(input, 0, (TAPS - 1) * sizeof(float));
    memset(delay_line, 0, sizeof(delay_line));
    #endif

    bkfir_ref(input, coefs, ref);

    #if (RUN_ON_HVX == 1)
    int32_t ret = qhl_fir_af(input, coefs, TAPS, LENGTH, output);
    #else
    int32_t ret = qhl_fir_af(&input[TAPS - 1], coefs, TAPS, LENGTH, output);
    #endif
    ASSERT_EQ(ret, 0);

    for (uint32_t i = 0; i < LENGTH; i++) {
        float diff = std::fabs(ref[i] - output[i]);
        EXPECT_LT(diff, 1e-3f) << "mismatch at i=" << i
                               << " taps=" << TAPS << " length=" << LENGTH
                               << " ref=" << ref[i] << " got=" << output[i];
        if (diff >= 1e-3f) break;
    }
}

static float invalid_aligned[4 * VLEN] __attribute__((aligned(VLEN)));

TEST(BKFIR_AF, InvalidInputs)
{
    float *aligned = invalid_aligned;

    // NOTE: qhdsp_fir_af (scalar) only validates NULL pointers, taps > 0 and
    // length > 0; it never checks pointer alignment (8-byte alignment is a
    // caller precondition, per qhdsp.h). Passing a misaligned pointer causes
    // an unaligned load and crashes the simulator instead of returning -1 on
    // the scalar build, so it is intentionally not tested here.
    EXPECT_EQ(qhl_fir_af(NULL,    aligned, 32, 128, aligned), -1);
    EXPECT_EQ(qhl_fir_af(aligned, NULL,    32, 128, aligned), -1);
    EXPECT_EQ(qhl_fir_af(aligned, aligned, 32, 128, NULL),    -1);
}

TEST(BKFIR_AF, ValidInputs)
{
    run_accuracy();
}
int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    #if (RUN_ON_HVX == 1)
        #if __HEXAGON_ARCH__ >= 68    
            return RUN_ALL_TESTS();
        #else
            std::cout<<"HVX float not supported on this architecture\n";
        #endif
    #else
        return RUN_ALL_TESTS();
    #endif
}
