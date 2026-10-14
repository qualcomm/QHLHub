/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_lms_ah.cpp

@brief
    Accuracy test for qhdsp_hvx_lms_ah (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#if (RUN_ON_HVX == 1)
#include <cstring>
#include "qhdsp_hvx.h"

#define VLEN 128
#define TAPS 64
#define LENGTH 256

static int16_t input[LENGTH];
static int16_t ydes[LENGTH];
static int16_t error[LENGTH];
static int16_t output[LENGTH];

static int16_t states[TAPS] __attribute__((aligned(VLEN)));
static int16_t coeffs[TAPS] __attribute__((aligned(VLEN)));
static int16_t ref_states[TAPS];
static int16_t ref_coeffs[TAPS];
static int16_t ref_error[LENGTH];
static int16_t ref_output[LENGTH];

static int16_t sat16(int32_t x)
{
    if (x >  32767) return  32767;
    if (x < -32768) return -32768;
    return (int16_t)x;
}

static int16_t mpy_s1_rnd_sat_h(int16_t x, int16_t y)
{
    int64_t p = ((int64_t)((int32_t)x * (int32_t)y) << 1) + 0x8000LL;
    if (p >  0x7FFFFFFFLL) p =  0x7FFFFFFFLL;
    if (p < -0x80000000LL) p = -0x80000000LL;
    return (int16_t)((int32_t)p >> 16);
}

static void fill_random_input(int16_t *input, int16_t *ydes, int16_t *coeffs,
                               uint32_t length, uint32_t taps)
{
    for (uint32_t i = 0; i < length; i++) {
        input[i] = (int16_t)((rand() % 2001) - 1000);
        ydes[i]  = (int16_t)((rand() % 2001) - 1000);
    }
    for (uint32_t i = 0; i < taps; i++)
        coeffs[i] = (int16_t)((rand() % 2001) - 1000);
}

static void generate_ref_output(const int16_t *input, const int16_t *ydes, int16_t rate,
                                  uint32_t taps, int16_t *states, int16_t *coeffs,
                                  int16_t *err_out, int16_t *output, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++) {
        states[0] = input[i];
        int32_t sum = 0;
        for (uint32_t j = 0; j < taps; j++) sum += (int32_t)coeffs[j] * (int32_t)states[j];
        int16_t out = sat16((int32_t)((int64_t)sum >> 15));
        output[i] = out;
        int16_t err = sat16((int32_t)ydes[i] - (int32_t)out);
        err_out[i] = err;
        int16_t scaled = mpy_s1_rnd_sat_h(err, rate);
        for (uint32_t j = 0; j < taps; j++)
            coeffs[j] = sat16((int32_t)coeffs[j] + (int32_t)mpy_s1_rnd_sat_h(scaled, states[j]));
        for (int32_t j = (int32_t)taps - 1; j > 0; j--)
            states[j] = states[j - 1];
    }
}

static void run_accuracy(uint32_t taps, uint32_t length)
{
    fill_random_input(input, ydes, coeffs, length, taps);

    memcpy(ref_coeffs, coeffs, taps * sizeof(int16_t));
    memset(states,     0, taps * sizeof(int16_t));
    memset(ref_states, 0, taps * sizeof(int16_t));

    const int16_t rate = 0x2666;

    generate_ref_output(input, ydes, rate, taps, ref_states, ref_coeffs, ref_error, ref_output, length);

    int16_t ret = qhdsp_hvx_lms_ah(input, ydes, rate, taps, states, coeffs, error, output, length);
    ASSERT_EQ(ret, 0);

    for (uint32_t i = 0; i < length; i++) {
        EXPECT_EQ(ref_output[i], output[i]) << "output mismatch at i=" << i << " taps=" << taps;
        EXPECT_EQ(ref_error[i],  error[i])  << "error mismatch at i="  << i << " taps=" << taps;
        if (ref_output[i] != output[i] || ref_error[i] != error[i]) break;
    }
}

TEST(LMS_AH, InvalidInputs)
{
    int16_t *states_ok = (int16_t *)memalign(VLEN, 4 * VLEN * sizeof(int16_t));
    int16_t *coeffs_ok = (int16_t *)memalign(VLEN, 4 * VLEN * sizeof(int16_t));
    ASSERT_TRUE(states_ok && coeffs_ok);
    int16_t  dummy[8]   = {};
    int16_t *misaligned = (int16_t *)((char *)states_ok + 2);

    EXPECT_EQ(qhdsp_hvx_lms_ah(NULL,  dummy, 0x2666, 32, states_ok,  coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ah(dummy, NULL,  0x2666, 32, states_ok,  coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ah(dummy, dummy, 0x2666, 32, NULL,       coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ah(dummy, dummy, 0x2666, 32, states_ok,  NULL,       dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ah(dummy, dummy, 0x2666, 32, states_ok,  coeffs_ok,  NULL,  dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ah(dummy, dummy, 0x2666, 32, states_ok,  coeffs_ok,  dummy, NULL,  4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ah(dummy, dummy, 0x2666, 32, misaligned, coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ah(dummy, dummy, 0x2666, 32, states_ok,  misaligned, dummy, dummy, 4), -1);

    free(states_ok);
    free(coeffs_ok);
}

TEST(LMS_AH, ValidInputs)
{
    run_accuracy(TAPS, LENGTH);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main(int argc, char **argv) { 
    std::cout<<"No scalar kernel supported for qhl_lms_ah\n";
    return 0; 
}
#endif // RUN_ON_HVX == 1
