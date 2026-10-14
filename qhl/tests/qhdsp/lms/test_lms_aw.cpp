/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_lms_aw.cpp

@brief
    Accuracy test for qhdsp_hvx_lms_aw (vector) function

=============================================================================**/
#include <iostream>
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <stdint.h>
#if RUN_ON_HVX == 1
#include "qhdsp_hvx.h"

#define VLEN 128
#define TAPS 64
#define LENGTH 256

static int32_t input[LENGTH];
static int32_t ydes[LENGTH];
static int32_t error[LENGTH];
static int32_t output[LENGTH];

static int32_t states[TAPS] __attribute__((aligned(VLEN)));
static int32_t coeffs[TAPS] __attribute__((aligned(VLEN)));
static int32_t ref_states[TAPS];
static int32_t ref_coeffs[TAPS];
static int32_t ref_error[LENGTH];
static int32_t ref_output[LENGTH];

static int32_t sat32_add(int32_t a, int32_t b)
{
    int64_t r = (int64_t)a + (int64_t)b;
    if (r >  0x7FFFFFFFLL) return  0x7FFFFFFF;
    if (r < -0x80000000LL) return (int32_t)0x80000000U;
    return (int32_t)r;
}

static int32_t sat32_sub(int32_t a, int32_t b)
{
    int64_t r = (int64_t)a - (int64_t)b;
    if (r >  0x7FFFFFFFLL) return  0x7FFFFFFF;
    if (r < -0x80000000LL) return (int32_t)0x80000000U;
    return (int32_t)r;
}

static int32_t mpy_w_s1_rnd_sat(int32_t x, int32_t y)
{
    int64_t p = ((int64_t)x * (int64_t)y + 0x40000000LL) >> 31;
    if (p >  0x7FFFFFFFLL) return  0x7FFFFFFF;
    if (p < -0x80000000LL) return (int32_t)0x80000000U;
    return (int32_t)p;
}

static void fill_random_input(int32_t *input, int32_t *ydes, int32_t *coeffs,
                               uint32_t length, uint32_t taps)
{
    for (uint32_t i = 0; i < length; i++) {
        input[i] = (int32_t)((rand() % 1600001) - 800000);
        ydes[i]  = (int32_t)((rand() % 1600001) - 800000);
    }
    for (uint32_t i = 0; i < taps; i++)
        coeffs[i] = (int32_t)((rand() % 1600001) - 800000);
}

static void generate_ref_output(const int32_t *input, const int32_t *ydes, int32_t rate,
                                  uint32_t taps, int32_t *states, int32_t *coeffs,
                                  int32_t *err_out, int32_t *output, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++) {
        states[0] = input[i];
        int32_t sum = 0;
        for (uint32_t j = 0; j < taps; j++) sum += mpy_w_s1_rnd_sat(coeffs[j], states[j]);
        output[i] = sum;
        int32_t err = sat32_sub(ydes[i], sum);
        err_out[i] = err;
        int32_t scaled = mpy_w_s1_rnd_sat(err, rate);
        for (uint32_t j = 0; j < taps; j++)
            coeffs[j] = sat32_add(coeffs[j], mpy_w_s1_rnd_sat(scaled, states[j]));
        for (int32_t j = (int32_t)taps - 1; j > 0; j--)
            states[j] = states[j - 1];
    }
}

static void run_accuracy(uint32_t taps, uint32_t length)
{
    fill_random_input(input, ydes, coeffs, length, taps);

    memcpy(ref_coeffs, coeffs, taps * sizeof(int32_t));
    memset(states,     0, taps * sizeof(int32_t));
    memset(ref_states, 0, taps * sizeof(int32_t));

    const int32_t rate = 0x26660000;

    generate_ref_output(input, ydes, rate, taps, ref_states, ref_coeffs, ref_error, ref_output, length);

    int16_t ret = qhdsp_hvx_lms_aw(input, ydes, rate, taps, states, coeffs, error, output, length);
    ASSERT_EQ(ret, 0);

    for (uint32_t i = 0; i < length; i++) {
        EXPECT_EQ(ref_output[i], output[i]) << "output mismatch at i=" << i << " taps=" << taps;
        EXPECT_EQ(ref_error[i],  error[i])  << "error mismatch at i="  << i << " taps=" << taps;
        if (ref_output[i] != output[i] || ref_error[i] != error[i]) break;
    }
}

TEST(LMS_AW, InvalidInputs)
{
    int32_t *states_ok = (int32_t *)memalign(VLEN, 4 * VLEN * sizeof(int32_t));
    int32_t *coeffs_ok = (int32_t *)memalign(VLEN, 4 * VLEN * sizeof(int32_t));
    ASSERT_TRUE(states_ok && coeffs_ok);
    int32_t  dummy[8]   = {};
    int32_t *misaligned = (int32_t *)((char *)states_ok + 4);

    EXPECT_EQ(qhdsp_hvx_lms_aw(NULL,  dummy, 0x26660000, 32, states_ok,  coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_aw(dummy, NULL,  0x26660000, 32, states_ok,  coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_aw(dummy, dummy, 0x26660000, 32, NULL,       coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_aw(dummy, dummy, 0x26660000, 32, states_ok,  NULL,       dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_aw(dummy, dummy, 0x26660000, 32, states_ok,  coeffs_ok,  NULL,  dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_aw(dummy, dummy, 0x26660000, 32, states_ok,  coeffs_ok,  dummy, NULL,  4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_aw(dummy, dummy, 0x26660000, 32, misaligned, coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_aw(dummy, dummy, 0x26660000, 32, states_ok,  misaligned, dummy, dummy, 4), -1);

    free(states_ok);
    free(coeffs_ok);
}

TEST(LMS_AW, ValidInputs)
{
    run_accuracy(TAPS, LENGTH);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() {     
    std::cout<<"No scalar kernel supported for qhl_lms_aw\n";
    return 0; }
#endif // RUN_ON_HVX == 1
