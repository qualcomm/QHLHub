/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_ah_vector_integrate_aw.c

@brief
    Accuracy test for qhblas_hvx_aw_vector_integrate_ah (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_aw_vector_integrate_ah(int16_t *input, int32_t *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_aw_vector_integrate_ah(input, output, size);
#else
    return 0;
#endif
}

#define ARR_LEN 1024

static const int16_t ranges[][2] = {
    {  INT16_MIN, -100       },
    { -100,        100       },
    {  100,        INT16_MAX }
};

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
    int32_t sum = 0;
    for (uint32_t i = 0; i < size; ++i) {
        sum += (int32_t)input_arr[i];
        ref_output[i] = sum;
    }
}

TEST(AwVectorIntegrateAhTest, InvalidInputs)
{
    EXPECT_EQ(qhl_aw_vector_integrate_ah(input_arr, output,  0),       -1);
    EXPECT_EQ(qhl_aw_vector_integrate_ah(input_arr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aw_vector_integrate_ah(input_arr, nullptr, 0),       -1);
    EXPECT_EQ(qhl_aw_vector_integrate_ah(nullptr,   output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_aw_vector_integrate_ah(nullptr,   output,  0),       -1);
    EXPECT_EQ(qhl_aw_vector_integrate_ah(nullptr,   nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aw_vector_integrate_ah(nullptr,   nullptr, 0),       -1);
}

TEST(AwVectorIntegrateAhTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr, ARR_LEN);
    generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_aw_vector_integrate_ah(input_arr, output, ARR_LEN), 0);

    for (size_t i = 0; i < ARR_LEN; ++i)
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_aw_vector_integrate_ah\n";
    return 0;
#endif
}
