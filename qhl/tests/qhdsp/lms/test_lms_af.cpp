/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_lms_af.cpp

@brief
    Accuracy test for qhdsp_hvx_lms_af (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#if RUN_ON_HVX == 1
#include <cstring>
#include <iostream>
#include "qhdsp_hvx.h"

#define VLEN      128
#define TOLERANCE 0.01f
#define TAPS      64
#define LENGTH    256

static float input[LENGTH];
static float ydes[LENGTH];
static float error[LENGTH];
static float output[LENGTH];

static float states[TAPS] __attribute__((aligned(VLEN)));
static float coeffs[TAPS] __attribute__((aligned(VLEN)));
static float ref_states[TAPS];
static float ref_coeffs[TAPS];
static float ref_error[LENGTH];
static float ref_output[LENGTH];

static void fill_random_input(float *input, float *ydes, float *coeffs,
                               uint32_t length, uint32_t taps)
{
    for (uint32_t i = 0; i < length; i++) {
        input[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
        ydes[i]  = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
    }
    for (uint32_t i = 0; i < taps; i++)
        coeffs[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
}

static void generate_ref_output(const float *input, const float *ydes, float rate,
                                  uint32_t taps, float *states, float *coeffs,
                                  float *err_out, float *output, uint32_t length)
{
    for (uint32_t i = 0; i < length; i++) {
        states[0] = input[i];
        float sum = 0.0f;
        for (uint32_t j = 0; j < taps; j++) sum += coeffs[j] * states[j];
        output[i] = sum;
        float err = ydes[i] - sum;
        err_out[i] = err;
        float scaled = err * rate;
        for (uint32_t j = 0; j < taps; j++) coeffs[j] += scaled * states[j];
        for (int32_t j = (int32_t)taps - 1; j > 0; j--) states[j] = states[j - 1];
    }
}

static void run_accuracy(uint32_t taps, uint32_t length)
{
    fill_random_input(input, ydes, coeffs, length, taps);

    memcpy(ref_coeffs, coeffs, taps * sizeof(float));
    memset(states,     0, taps * sizeof(float));
    memset(ref_states, 0, taps * sizeof(float));

    generate_ref_output(input, ydes, 0.001f, taps, ref_states, ref_coeffs, ref_error, ref_output, length);

    int16_t ret = qhdsp_hvx_lms_af(input, ydes, 0.001f, taps, states, coeffs, error, output, length);
    ASSERT_EQ(ret, 0);

    for (uint32_t i = 0; i < length; i++) {
        float d_out = fabsf(ref_output[i] - output[i]);
        float d_err = fabsf(ref_error[i]  - error[i]);
        EXPECT_LT(d_out, TOLERANCE) << "output mismatch at i=" << i << " taps=" << taps;
        EXPECT_LT(d_err, TOLERANCE) << "error mismatch at i="  << i << " taps=" << taps;
        if (d_out >= TOLERANCE || d_err >= TOLERANCE) break;
    }
}

TEST(LMS_AF, InvalidInputs)
{
    float *states_ok = (float *)memalign(VLEN, 4 * VLEN * sizeof(float));
    float *coeffs_ok = (float *)memalign(VLEN, 4 * VLEN * sizeof(float));
    ASSERT_TRUE(states_ok && coeffs_ok);
    float  dummy[8]   = {};
    float *misaligned = (float *)((char *)states_ok + 4);

    EXPECT_EQ(qhdsp_hvx_lms_af(NULL,  dummy, 0.001f, 32, states_ok,  coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_af(dummy, NULL,  0.001f, 32, states_ok,  coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_af(dummy, dummy, 0.001f, 32, NULL,       coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_af(dummy, dummy, 0.001f, 32, states_ok,  NULL,       dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_af(dummy, dummy, 0.001f, 32, states_ok,  coeffs_ok,  NULL,  dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_af(dummy, dummy, 0.001f, 32, states_ok,  coeffs_ok,  dummy, NULL,  4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_af(dummy, dummy, 0.001f, 32, misaligned, coeffs_ok,  dummy, dummy, 4), -1);
    EXPECT_EQ(qhdsp_hvx_lms_af(dummy, dummy, 0.001f, 32, states_ok,  misaligned, dummy, dummy, 4), -1);

    free(states_ok);
    free(coeffs_ok);
}

TEST(LMS_AF, ValidInputs)
{
    run_accuracy(TAPS, LENGTH);
}
int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    #if __HVX_ARCH__ >= 68 
        return RUN_ALL_TESTS();
    #else
        std::cout<<"HVX float not supported on this architecture\n";
    #endif
}
#else
int main() { 
    std::cout<<"No scalar kernel supported for qhl_lms_af\n";
    return 0; }
#endif // RUN_ON_HVX == 1
