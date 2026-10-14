/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_vector_hadamard_af.c

@brief
    Accuracy test for qhblas_hvx_vector_hadamard_af (vector) and 
    qhblas_vector_hadamard_af (scalar) function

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

static int32_t qhl_vector_hadamard_af(float *input_1, float *input_2,
                                       float *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_vector_hadamard_af(input_1, input_2, output, size);
#else
    return qhblas_vector_hadamard_af(input_1, input_2, output, size);
#endif
}

#define ARR_LEN   1024
#define TOLERANCE 0.1f

#if RUN_ON_HVX == 1
static const float ranges[][2] = {
    { -1000.0f, -100.0f },
    {  -100.0f,  100.0f },
    {   100.0f, 1000.0f }
};
#else
static const float ranges[][2] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};
#endif

static float input_arr1[ARR_LEN];
static float input_arr2[ARR_LEN];
static float output[ARR_LEN];
static float ref_output[ARR_LEN];

static void fill_random_input(float *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const float lo = ranges[i % num_ranges][0];
        const float hi = ranges[i % num_ranges][1];
        arr[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }
}

static void generate_ref_output(uint32_t size)
{
    for (uint32_t i = 0; i < size; ++i)
        ref_output[i] = input_arr1[i] * input_arr2[i];
}

TEST(VectorHadamardAfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_vector_hadamard_af(input_arr1,  input_arr2,  output,  0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_af(input_arr1,  input_arr2,  nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_af(input_arr1,  input_arr2,  nullptr, 0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_af(input_arr1,  nullptr,     output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_af(input_arr1,  nullptr,     output,  0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_af(input_arr1,  nullptr,     nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_af(input_arr1,  nullptr,     nullptr, 0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_af(nullptr,     input_arr2,  output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_af(nullptr,     input_arr2,  output,  0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_af(nullptr,     input_arr2,  nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_af(nullptr,     input_arr2,  nullptr, 0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_af(nullptr,     nullptr,     output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_af(nullptr,     nullptr,     output,  0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_af(nullptr,     nullptr,     nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_af(nullptr,     nullptr,     nullptr, 0),       -1);
}

TEST(VectorHadamardAfTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr1, ARR_LEN);
    fill_random_input(input_arr2, ARR_LEN);
    generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_vector_hadamard_af(input_arr1, input_arr2, output, ARR_LEN), 0);

    for (size_t i = 0; i < ARR_LEN; ++i)
        EXPECT_NEAR(output[i], ref_output[i], TOLERANCE) << "Mismatch at index " << i;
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
