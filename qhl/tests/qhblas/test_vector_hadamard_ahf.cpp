/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_vector_hadamard_ahf.c

@brief
    Accuracy test for qhblas_hvx_vector_hadamard_ahf (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_vector_hadamard_ahf(__fp16 *input_1, __fp16 *input_2,
                                        __fp16 *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_vector_hadamard_ahf(input_1, input_2, output, size);
#else
    return 0;
#endif
}

#define ARR_LEN 1024

static const float ranges[][2] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static __fp16 input_arr1[ARR_LEN];
static __fp16 input_arr2[ARR_LEN];
static __fp16 output_arr[ARR_LEN];
static float  ref_output[ARR_LEN];

static void fill_random_input(__fp16 *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        arr[i] = static_cast<__fp16>(lo + (static_cast<double>(rand()) /
                                           static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

static void generate_ref_output(uint32_t size)
{
    for (uint32_t i = 0; i < size; ++i)
        ref_output[i] = static_cast<float>(input_arr1[i]) * static_cast<float>(input_arr2[i]);
}

TEST(VectorHadamardAhfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_vector_hadamard_ahf(input_arr1,  input_arr2,  output_arr, 0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(input_arr1,  input_arr2,  nullptr,    ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(input_arr1,  input_arr2,  nullptr,    0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(input_arr1,  nullptr,     output_arr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(input_arr1,  nullptr,     output_arr, 0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(input_arr1,  nullptr,     nullptr,    ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(input_arr1,  nullptr,     nullptr,    0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(nullptr,     input_arr2,  output_arr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(nullptr,     input_arr2,  output_arr, 0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(nullptr,     input_arr2,  nullptr,    ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(nullptr,     input_arr2,  nullptr,    0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(nullptr,     nullptr,     output_arr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(nullptr,     nullptr,     output_arr, 0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(nullptr,     nullptr,     nullptr,    ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_ahf(nullptr,     nullptr,     nullptr,    0),       -1);
}

TEST(VectorHadamardAhfTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr1, ARR_LEN);
    fill_random_input(input_arr2, ARR_LEN);
    generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_vector_hadamard_ahf(input_arr1, input_arr2, output_arr, ARR_LEN), 0);

    for (size_t i = 0; i < ARR_LEN; ++i)
        EXPECT_NEAR(static_cast<float>(output_arr[i]),
                    static_cast<float>(static_cast<__fp16>(ref_output[i])),
                    1e-3f) << "Mismatch at index " << i;
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
  #if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79
    return RUN_ALL_TESTS();
  #else
    std::cout << "HVX float not supported for this architecture\n";
    return 0;
  #endif
#else
    std::cout << "No scalar kernel supported for qhl_vector_hadamard_ahf\n";
    return 0;
#endif
}
