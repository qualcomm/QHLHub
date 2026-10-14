/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_w_vector_dot_aw.c

@brief
    Accuracy test for qhblas_hvx_w_vector_dot_aw (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_w_vector_dot_aw(int32_t *input_1, int32_t *input_2,
                                    int32_t *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_w_vector_dot_aw(input_1, input_2, output, size);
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

static int32_t input_arr1[ARR_LEN];
static int32_t input_arr2[ARR_LEN];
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
    int32_t result = 0;
    int32_t mpy;
    for (uint32_t i = 0; i < size; ++i) {
        mpy = (int32_t)(((int64_t)input_arr1[i] * (int64_t)input_arr2[i] + 0x40000000) >> 31);
        result += (mpy == (int32_t)0x80000000 ? 0x7fffffff : mpy);
    }
    return result;
}

TEST(WVectorDotAwTest, InvalidInputs)
{
    EXPECT_EQ(qhl_w_vector_dot_aw(input_arr1,  input_arr2,  &output, 0),       -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(input_arr1,  input_arr2,  nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(input_arr1,  input_arr2,  nullptr, 0),       -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(input_arr1,  nullptr,     &output, ARR_LEN), -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(input_arr1,  nullptr,     &output, 0),       -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(input_arr1,  nullptr,     nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(input_arr1,  nullptr,     nullptr, 0),       -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(nullptr,     input_arr2,  &output, ARR_LEN), -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(nullptr,     input_arr2,  &output, 0),       -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(nullptr,     input_arr2,  nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(nullptr,     input_arr2,  nullptr, 0),       -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(nullptr,     nullptr,     &output, ARR_LEN), -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(nullptr,     nullptr,     &output, 0),       -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(nullptr,     nullptr,     nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_w_vector_dot_aw(nullptr,     nullptr,     nullptr, 0),       -1);
}

TEST(WVectorDotAwTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr1, ARR_LEN);
    fill_random_input(input_arr2, ARR_LEN);
    const int32_t ref = generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_w_vector_dot_aw(input_arr1, input_arr2, &output, ARR_LEN), 0);
    EXPECT_EQ(output, ref);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_w_vector_dot_aw\n";
    return 0;
#endif
}
