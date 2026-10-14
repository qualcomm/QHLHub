/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_fir_ah.cpp

@brief
    Accuracy test for qhdsp_hvx_bkfir_ah (vector) and 
    qhdsp_fir_ah (scalar) function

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
#include "test_data/coeffs/fir_coeffs_h.h"
#endif

#define VLEN 128
#define TAPS 64
#define LENGTH 512

static int16_t input[LENGTH + TAPS]  __attribute__((aligned(VLEN)));
static int16_t coefs[TAPS]           __attribute__((aligned(VLEN)));
static int16_t output[LENGTH]        __attribute__((aligned(VLEN)));
static int16_t ref[LENGTH]           __attribute__((aligned(VLEN)));

static int16_t sat16(int32_t x)
{
    if (x >  32767) return  32767;
    if (x < -32768) return -32768;
    return (int16_t)x;
}

static int32_t qhl_fir_ah(const int16_t *input, const int16_t *coefs,
                       uint32_t taps, uint32_t length, int16_t *output)
{
#if (RUN_ON_HVX == 1)
    return qhdsp_hvx_bkfir_ah(input, coefs, taps, length, output);
#else
    return qhdsp_fir_ah((int16_t *)input, (int16_t *)coefs, taps, length, output);
#endif
}

static void bkfir_ref(const int16_t *x, const int16_t *h, int16_t *y)
{
    for (uint32_t i = 0; i < LENGTH; i++) {
        int32_t sum = 0;
        for (uint32_t j = 0; j < TAPS; j++)
            sum += (int32_t)h[j] * (int32_t)x[i + j];
        y[i] = sat16(sum >> 15);
    }
}

static void run_accuracy(void)
{
    for (uint32_t i = 0; i < LENGTH + TAPS; i++)
        input[i] = (int16_t)((rand() % 2001) - 1000);
    #if (RUN_ON_HVX ==1)
    for (uint32_t i = 0; i < TAPS; i++)
        coefs[i] = (int16_t)((rand() % 2001) - 1000);
    #else
    memcpy((void *)coefs, (const void *)fir_coeffs_2kHz_LP_64taps_h, TAPS * sizeof(int16_t));
    #endif

    bkfir_ref(input, coefs, ref);

    int32_t ret = qhl_fir_ah(input, coefs, TAPS, LENGTH, output);
    ASSERT_EQ(ret, 0);

    for (uint32_t i = 0; i < LENGTH; i++) {
        EXPECT_EQ(ref[i], output[i]) << "mismatch at i=" << i
                                     << " taps=" << TAPS << " length=" << LENGTH;
        if (ref[i] != output[i]) break;
    }
}

static int16_t invalid_aligned[4 * VLEN] __attribute__((aligned(VLEN)));

TEST(BKFIR_AH, InvalidInputs)
{
    int16_t *aligned = invalid_aligned;

    // NOTE: qhdsp_fir_ah only validates NULL pointers, length > 0 and taps >= 8;
    // it never checks pointer alignment (8-byte alignment is a caller precondition,
    // per qhdsp.h). Passing a misaligned pointer causes an unaligned memd load and
    // crashes the simulator instead of returning -1, so it is intentionally not tested here.
    // taps=4 is invalid on both paths: scalar requires taps > 7, HVX requires taps % 64 == 0.
    EXPECT_EQ(qhl_fir_ah(NULL,    aligned, 64, 128, aligned), -1);
    EXPECT_EQ(qhl_fir_ah(aligned, NULL,    64, 128, aligned), -1);
    EXPECT_EQ(qhl_fir_ah(aligned, aligned, 64, 128, NULL),    -1);
    EXPECT_EQ(qhl_fir_ah(aligned, aligned, 4,  128, aligned), -1);
}

TEST(BKFIR_AH, ValidInputs)
{
    run_accuracy();
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
