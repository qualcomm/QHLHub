/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_h_vector_self_max_ah.c

@brief
    Accuracy test for qhblas_hvx_h_vector_self_max_ah (vector) function
                and qhblas_h_vector_self_max_ah (scalar) function
=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#else
#include "qhblas.h"
#endif

static int32_t qhl_h_vector_self_max_ah(int16_t *input, int16_t *maximum, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_h_vector_self_max_ah(input, maximum, size);
#else
    return qhblas_h_vector_self_max_ah(input, maximum, size);
#endif
}
#define ARR_LEN 1024
#if (RUN_ON_HVX == 1)
static const int16_t ranges[][2] = {
    {  INT16_MIN, -1000      },
    { -1000,       1000      },
    {  1000,       INT16_MAX }
};
#else
static const int16_t ranges[][2] = {
    {  INT16_MIN, -1000      },
    { -1000,      -100       },
    { -100,        100       },
    {  100,        1000      },
    {  1000,       INT16_MAX }
};
#endif

static int16_t input_arr[ARR_LEN];
static int16_t output;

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

static int16_t generate_ref_output(uint32_t size)
{
    int16_t max_val = input_arr[0];
    for (uint32_t i = 0; i < size; ++i)
        max_val = (input_arr[i] > max_val) ? input_arr[i] : max_val;
    return max_val;
}

TEST(HVectorSelfMaxAhTest, InvalidInputs)
{
    EXPECT_EQ(qhl_h_vector_self_max_ah(input_arr, &output, 0),       -1);
    EXPECT_EQ(qhl_h_vector_self_max_ah(input_arr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_self_max_ah(input_arr, nullptr, 0),       -1);
    EXPECT_EQ(qhl_h_vector_self_max_ah(nullptr,   &output, ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_self_max_ah(nullptr,   &output, 0),       -1);
    EXPECT_EQ(qhl_h_vector_self_max_ah(nullptr,   nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_self_max_ah(nullptr,   nullptr, 0),       -1);
}

TEST(HVectorSelfMaxAhTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr, ARR_LEN);
    const int16_t ref = generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_h_vector_self_max_ah(input_arr, &output, ARR_LEN), 0);
    EXPECT_EQ(output, ref);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
