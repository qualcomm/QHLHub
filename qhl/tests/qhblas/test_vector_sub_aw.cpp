/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_vector_sub_aw.c

@brief
    Accuracy test for qhblas_hvx_vector_sub_aw (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_vector_sub_aw(int32_t *input_1, int32_t *input_2,
                                  int32_t *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_vector_sub_aw(input_1, input_2, output, size);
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
static int32_t output[ARR_LEN];
static int32_t ref_output[ARR_LEN];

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

static void generate_ref_output(uint32_t size)
{
    for (uint32_t i = 0; i < size; ++i) {
        int64_t diff = (int64_t)input_arr1[i] - (int64_t)input_arr2[i];
        diff = ((diff > 2147483647) ? 2147483647 : ((diff < -2147483647) ? -2147483648LL : diff));
        ref_output[i] = (int32_t)diff;
    }
}

TEST(VectorSubAwTest, InvalidInputs)
{
    EXPECT_EQ(qhl_vector_sub_aw(input_arr1,  input_arr2,  output,  0),       -1);
    EXPECT_EQ(qhl_vector_sub_aw(input_arr1,  input_arr2,  nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_sub_aw(input_arr1,  input_arr2,  nullptr, 0),       -1);
    EXPECT_EQ(qhl_vector_sub_aw(input_arr1,  nullptr,     output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_sub_aw(input_arr1,  nullptr,     output,  0),       -1);
    EXPECT_EQ(qhl_vector_sub_aw(input_arr1,  nullptr,     nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_sub_aw(input_arr1,  nullptr,     nullptr, 0),       -1);
    EXPECT_EQ(qhl_vector_sub_aw(nullptr,     input_arr2,  output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_sub_aw(nullptr,     input_arr2,  output,  0),       -1);
    EXPECT_EQ(qhl_vector_sub_aw(nullptr,     input_arr2,  nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_sub_aw(nullptr,     input_arr2,  nullptr, 0),       -1);
    EXPECT_EQ(qhl_vector_sub_aw(nullptr,     nullptr,     output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_sub_aw(nullptr,     nullptr,     output,  0),       -1);
    EXPECT_EQ(qhl_vector_sub_aw(nullptr,     nullptr,     nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_sub_aw(nullptr,     nullptr,     nullptr, 0),       -1);
}

TEST(VectorSubAwTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr1, ARR_LEN);
    fill_random_input(input_arr2, ARR_LEN);
    generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_vector_sub_aw(input_arr1, input_arr2, output, ARR_LEN), 0);

    for (size_t i = 0; i < ARR_LEN; ++i)
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_vector_sub_aw\n";
    return 0;
#endif
}
