/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_lms_ahf.cpp

@brief
    Accuracy test for qhdsp_hvx_lms_ahf (vector) function

=============================================================================**/
#include <iostream>
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <stdint.h>
#if RUN_ON_HVX == 1
#include "qhdsp_hvx.h"

#define VLEN      128
#define TOLERANCE 0.5f
#define TAPS      64
#define LENGTH    256

static __fp16 input[LENGTH];
static __fp16 ydes[LENGTH];
static __fp16 error[LENGTH];
static __fp16 output[LENGTH];

static __fp16 states[TAPS] __attribute__((aligned(VLEN)));
static __fp16 coeffs[TAPS] __attribute__((aligned(VLEN)));
static float  ref_states[TAPS];
static float  ref_coeffs[TAPS];
static float  ref_error[LENGTH];
static float  ref_output[LENGTH];

static void fill_random_input(__fp16 *input, __fp16 *ydes, __fp16 *coeffs,
                               uint32_t length, uint32_t taps)
{
    for (uint32_t i = 0; i < length; i++) {
        input[i] = (__fp16)(-1.0f + 2.0f * ((float)rand() / (float)RAND_MAX));
        ydes[i]  = (__fp16)(-1.0f + 2.0f * ((float)rand() / (float)RAND_MAX));
    }
    for (uint32_t i = 0; i < taps; i++)
        coeffs[i] = (__fp16)(-1.0f + 2.0f * ((float)rand() / (float)RAND_MAX));
}

static void generate_ref_output(const __fp16 *input, const __fp16 *ydes, float rate,
                                  uint32_t taps, float *states, float *coeffs,
                                  float *err_out, float *output, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++) {
        states[0] = (float)input[i];
        float sum = 0.0f;
        for (uint32_t j = 0; j < taps; j++) sum += coeffs[j] * states[j];
        output[i] = sum;
        float err = (float)ydes[i] - sum;
        err_out[i] = err;
        float scaled = err * rate;
        for (uint32_t j = 0; j < taps; j++) coeffs[j] += scaled * states[j];
        for (int32_t j = (int32_t)taps - 1; j > 0; j--) states[j] = states[j - 1];
    }
}

static void run_accuracy(uint32_t taps, uint32_t length)
{
    fill_random_input(input, ydes, coeffs, length, taps);

    for (uint32_t i = 0; i < taps; i++) ref_coeffs[i] = (float)coeffs[i];
    memset(states,     0, taps * sizeof(__fp16));
    memset(ref_states, 0, taps * sizeof(float));

    __fp16 rate = 0.0001f;

    generate_ref_output(input, ydes, (float)rate, taps, ref_states, ref_coeffs, ref_error, ref_output, length);

    int16_t ret = qhdsp_hvx_lms_ahf(input, ydes, &rate, taps, states, coeffs, error, output, length);
    ASSERT_EQ(ret, 0);

    for (uint32_t i = 0; i < length; i++) {
        float d_out = fabsf(ref_output[i] - (float)output[i]);
        float d_err = fabsf(ref_error[i]  - (float)error[i]);
        EXPECT_LT(d_out, TOLERANCE) << "output mismatch at i=" << i << " taps=" << taps;
        EXPECT_LT(d_err, TOLERANCE) << "error mismatch at i="  << i << " taps=" << taps;
        if (d_out >= TOLERANCE || d_err >= TOLERANCE) break;
    }
}

TEST(LMS_AHF, InvalidInputs)
{
    __fp16 *states_ok = (__fp16 *)memalign(VLEN, 4 * VLEN * sizeof(__fp16));
    __fp16 *coeffs_ok = (__fp16 *)memalign(VLEN, 4 * VLEN * sizeof(__fp16));
    ASSERT_TRUE(states_ok && coeffs_ok);
    __fp16  dummy[8]   = {};
    __fp16  rate_val   = 0.0001f;
    __fp16 *misaligned = (__fp16 *)((char *)states_ok + 2);

    EXPECT_EQ(qhdsp_hvx_lms_ahf(NULL,  dummy, &rate_val, 32, states_ok,  coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ahf(dummy, NULL,  &rate_val, 32, states_ok,  coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ahf(dummy, dummy, &rate_val, 32, NULL,       coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ahf(dummy, dummy, &rate_val, 32, states_ok,  NULL,       dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ahf(dummy, dummy, &rate_val, 32, states_ok,  coeffs_ok,  NULL,  dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ahf(dummy, dummy, &rate_val, 32, states_ok,  coeffs_ok,  dummy, NULL,  4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ahf(dummy, dummy, &rate_val, 32, misaligned, coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_ahf(dummy, dummy, &rate_val, 32, states_ok,  misaligned, dummy, dummy, 4), -1);

    free(states_ok);
    free(coeffs_ok);
}

TEST(LMS_AHF, ValidInputs)
{
    run_accuracy(TAPS, LENGTH);
}
int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    #if __HEXAGON_ARCH__ >= 68
    return RUN_ALL_TESTS();
    #else
    std::cout<<"HVX float not supported on this architecture\n";
    #endif
}
#else
int main() { 
    std::cout<<"No scalar kernel supported for qhl_lms_ahf\n";
    return 0; }
#endif // RUN_ON_HVX == 1
