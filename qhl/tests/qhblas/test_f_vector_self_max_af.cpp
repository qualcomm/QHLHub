/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_f_vector_self_max_af.c

@brief
    Accuracy test for qhblas_hvx_f_vector_self_max_af (vector) and 
        qhblas_f_vector_self_max_af (scalar) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#else
#include "qhblas.h"
#endif

static int32_t qhl_f_vector_self_max_af(float *input, float *maximum, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_f_vector_self_max_af(input, maximum, size);
#else
    return qhblas_f_vector_self_max_af((float *)__builtin_assume_aligned(input, 8), maximum, size);
#endif
}

#define ARR_LEN 1024

static const float ranges[][2] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f     },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static float input_arr[ARR_LEN];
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
    float max_val = input_arr[0];
    for (uint32_t i = 0; i < size; ++i)
        max_val = (input_arr[i] > max_val) ? input_arr[i] : max_val;
    return max_val;
}

TEST(FVectorSelfMaxAfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_f_vector_self_max_af(input_arr, &output, 0),       -1);
    EXPECT_EQ(qhl_f_vector_self_max_af(input_arr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_f_vector_self_max_af(input_arr, nullptr, 0),       -1);
    EXPECT_EQ(qhl_f_vector_self_max_af(nullptr,   &output, ARR_LEN), -1);
    EXPECT_EQ(qhl_f_vector_self_max_af(nullptr,   &output, 0),       -1);
    EXPECT_EQ(qhl_f_vector_self_max_af(nullptr,   nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_f_vector_self_max_af(nullptr,   nullptr, 0),       -1);
}

TEST(FVectorSelfMaxAfTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr, ARR_LEN);
    const float ref = generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_f_vector_self_max_af(input_arr, &output, ARR_LEN), 0);
    EXPECT_NEAR(output, ref, 1e-6f);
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
