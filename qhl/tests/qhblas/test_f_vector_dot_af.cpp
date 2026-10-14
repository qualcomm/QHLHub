/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_f_vector_dot_af.c

@brief
    Accuracy test for qhblas_hvx_f_vector_dot_af (vector) / qhblas_f_vector_dot_af (scalar) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#else
#include "qhblas.h"
#endif

static int32_t qhl_f_vector_dot_af(float *input_1, float *input_2,
                                    float *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_f_vector_dot_af(input_1, input_2, output, size);
#else
    return qhblas_f_vector_dot_af(input_1, input_2, output, size);
#endif
}
#if (RUN_ON_HVX == 1)
#define ARR_LEN   1024
#define TOLERANCE (1e-5f * ARR_LEN)
static const float ranges[][2] = {
    { -1.0f,   -1.0f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};
#else
#define ARR_LEN  128
#define TOLERANCE 1e-6f
static const float ranges[][2] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};
#endif

static float input_arr1[ARR_LEN];
static float input_arr2[ARR_LEN];
static float output;

static void fill_random_input(float *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const float lo = ranges[i % num_ranges][0];
        const float hi = ranges[i % num_ranges][1];
        arr[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }
}

static float generate_ref_output(uint32_t size)
{
    float ref = 0.0f;
    for (uint32_t i = 0; i < size; ++i)
        ref += input_arr1[i] * input_arr2[i];
    return ref;
}

TEST(FVectorDotAfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_f_vector_dot_af(input_arr1,  input_arr2,  &output,  0),       -1);
    EXPECT_EQ(qhl_f_vector_dot_af(input_arr1,  input_arr2,  nullptr,  ARR_LEN), -1);
    EXPECT_EQ(qhl_f_vector_dot_af(input_arr1,  input_arr2,  nullptr,  0),       -1);
    EXPECT_EQ(qhl_f_vector_dot_af(input_arr1,  nullptr,     &output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_f_vector_dot_af(input_arr1,  nullptr,     &output,  0),       -1);
    EXPECT_EQ(qhl_f_vector_dot_af(input_arr1,  nullptr,     nullptr,  ARR_LEN), -1);
    EXPECT_EQ(qhl_f_vector_dot_af(input_arr1,  nullptr,     nullptr,  0),       -1);
    EXPECT_EQ(qhl_f_vector_dot_af(nullptr,     input_arr2,  &output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_f_vector_dot_af(nullptr,     input_arr2,  &output,  0),       -1);
    EXPECT_EQ(qhl_f_vector_dot_af(nullptr,     input_arr2,  nullptr,  ARR_LEN), -1);
    EXPECT_EQ(qhl_f_vector_dot_af(nullptr,     input_arr2,  nullptr,  0),       -1);
    EXPECT_EQ(qhl_f_vector_dot_af(nullptr,     nullptr,     &output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_f_vector_dot_af(nullptr,     nullptr,     &output,  0),       -1);
    EXPECT_EQ(qhl_f_vector_dot_af(nullptr,     nullptr,     nullptr,  ARR_LEN), -1);
    EXPECT_EQ(qhl_f_vector_dot_af(nullptr,     nullptr,     nullptr,  0),       -1);
}

TEST(FVectorDotAfTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr1, ARR_LEN);
    fill_random_input(input_arr2, ARR_LEN);
    const float ref = generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_f_vector_dot_af(input_arr1, input_arr2, &output, ARR_LEN), 0);
    EXPECT_NEAR(output, ref, TOLERANCE) << "Dot product mismatch";
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
  #if __HEXAGON_ARCH__ >= 68
    return RUN_ALL_TESTS();
  #else
    std::cout << "HVX float not supported for this architecture\n";
    return 0;
  #endif
#else
    return RUN_ALL_TESTS();
#endif
}

