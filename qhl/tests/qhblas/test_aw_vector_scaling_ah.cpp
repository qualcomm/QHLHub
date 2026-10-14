/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_aw_vector_scaling_ah.c

@brief
    Accuracy test for qhblas_hvx_aw_vector_scaling_ah (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_aw_vector_scaling_ah(int16_t *input, int16_t scale_factor,
                                         int32_t *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_aw_vector_scaling_ah(input, scale_factor, output, size);
#else
    return 0;
#endif
}

#define ARR_LEN 1024

static const int16_t ranges[][2] = {
    {  INT16_MIN, -1000      },
    { -1000,      -100       },
    { -100,        100       },
    {  100,        1000      },
    {  1000,       INT16_MAX }
};

static const int16_t scale_factor = (int16_t)(0.3 * 32768);

static int16_t input_arr[ARR_LEN];
static int32_t output[ARR_LEN];
static int32_t ref_output[ARR_LEN];

static void fill_random_input(int16_t *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        arr[i] = static_cast<int16_t>(lo + (static_cast<double>(rand()) /
                                            static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

static void generate_ref_output(uint32_t size)
{
    for (uint32_t i = 0; i < size; ++i)
        ref_output[i] = ((int32_t)input_arr[i] * (int32_t)scale_factor) << 1;
}

TEST(AwVectorScalingAhTest, InvalidInputs)
{
    EXPECT_EQ(qhl_aw_vector_scaling_ah(input_arr, scale_factor, output,  0),       -1);
    EXPECT_EQ(qhl_aw_vector_scaling_ah(input_arr, scale_factor, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aw_vector_scaling_ah(input_arr, scale_factor, nullptr, 0),       -1);
    EXPECT_EQ(qhl_aw_vector_scaling_ah(nullptr,   scale_factor, output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_aw_vector_scaling_ah(nullptr,   scale_factor, output,  0),       -1);
    EXPECT_EQ(qhl_aw_vector_scaling_ah(nullptr,   scale_factor, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aw_vector_scaling_ah(nullptr,   scale_factor, nullptr, 0),       -1);
}

TEST(AwVectorScalingAhTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr, ARR_LEN);
    generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_aw_vector_scaling_ah(input_arr, scale_factor, output, ARR_LEN), 0);

    for (size_t i = 0; i < ARR_LEN; ++i)
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_aw_vector_scaling_ah\n";
    return 0;
#endif
}
