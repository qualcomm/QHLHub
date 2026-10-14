/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_w_vector_self_min_aw.c

@brief
    Accuracy test for qhblas_hvx_w_vector_self_min_aw (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_w_vector_self_min_aw(int32_t *input, int32_t *minimum, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_w_vector_self_min_aw(input, minimum, size);
#else
    return 0;
#endif
}

#define ARR_LEN 1024

static const int32_t ranges[][2] = {
    { -200000, -10000 },
    {  -10000,  -1000 },
    {   -1000,   1000 },
    {    1000,  10000 },
    {   10000, 200000 }
};

static int32_t input_arr[ARR_LEN];
static int32_t output;

static void fill_random_input(int32_t *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        arr[i] = static_cast<int32_t>(lo + (static_cast<double>(rand()) /
                                            static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

static int32_t generate_ref_output(uint32_t size)
{
    int32_t min_val = input_arr[0];
    for (uint32_t i = 0; i < size; ++i)
        min_val = (min_val > input_arr[i]) ? input_arr[i] : min_val;
    return min_val;
}

TEST(WVectorSelfMinAwTest, InvalidInputs)
{
    EXPECT_EQ(qhl_w_vector_self_min_aw(input_arr, &output, 0),       -1);
    EXPECT_EQ(qhl_w_vector_self_min_aw(input_arr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_w_vector_self_min_aw(input_arr, nullptr, 0),       -1);
    EXPECT_EQ(qhl_w_vector_self_min_aw(nullptr,   &output, ARR_LEN), -1);
    EXPECT_EQ(qhl_w_vector_self_min_aw(nullptr,   &output, 0),       -1);
    EXPECT_EQ(qhl_w_vector_self_min_aw(nullptr,   nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_w_vector_self_min_aw(nullptr,   nullptr, 0),       -1);
}

TEST(WVectorSelfMinAwTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr, ARR_LEN);
    const int32_t ref = generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_w_vector_self_min_aw(input_arr, &output, ARR_LEN), 0);
    EXPECT_EQ(output, ref);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_w_vector_self_min_aw\n";
    return 0;
#endif
}
