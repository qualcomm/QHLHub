/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_h_vector_dot_ab.c

@brief
    Accuracy test for qhblas_hvx_h_vector_dot_ab (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_h_vector_dot_ab(int8_t *input_1, int8_t *input_2,
                                    int16_t *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_h_vector_dot_ab(input_1, input_2, output, size);
#else
    return 0;
#endif
}

#define ARR_LEN 1024

static const int8_t ranges[][2] = {
    {  INT8_MIN, -50       },
    { -50,        50       },
    {  50,        INT8_MAX }
};

static void fill_random_input(int8_t *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        arr[i] = static_cast<int8_t>(lo + (static_cast<double>(rand()) /
                                           static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

static int32_t generate_ref_output(const int8_t *a, const int8_t *b, size_t len)
{
    int16_t acc = 0;
    for (size_t i = 0; i < len; ++i)
        acc += static_cast<int16_t>(a[i]) * static_cast<int16_t>(b[i]);
    return acc << 1;
}

static int8_t  input_arr1[ARR_LEN];
static int8_t  input_arr2[ARR_LEN];
static int16_t output;

TEST(HVectorDotAbTest, InvalidInputs)
{
    srand(12345);
    fill_random_input(input_arr1, ARR_LEN);
    fill_random_input(input_arr2, ARR_LEN);

    EXPECT_EQ(qhl_h_vector_dot_ab(input_arr1,  input_arr2,  &output,  0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(input_arr1,  input_arr2,  nullptr,  ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(input_arr1,  input_arr2,  nullptr,  0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(input_arr1,  nullptr,     &output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(input_arr1,  nullptr,     &output,  0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(input_arr1,  nullptr,     nullptr,  ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(input_arr1,  nullptr,     nullptr,  0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(nullptr,      input_arr2,  &output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(nullptr,      input_arr2,  &output,  0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(nullptr,      input_arr2,  nullptr,  ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(nullptr,      input_arr2,  nullptr,  0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(nullptr,      nullptr,     &output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(nullptr,      nullptr,     &output,  0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(nullptr,      nullptr,     nullptr,  ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ab(nullptr,      nullptr,     nullptr,  0),       -1);
}

TEST(HVectorDotAbTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr1, ARR_LEN);
    fill_random_input(input_arr2, ARR_LEN);
    const int32_t ref = generate_ref_output(input_arr1, input_arr2, ARR_LEN);

    EXPECT_EQ(qhl_h_vector_dot_ab(input_arr1, input_arr2, &output, ARR_LEN), 0);
    EXPECT_EQ(output, static_cast<int16_t>(ref));
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_h_vector_dot_ab\n";
    return 0;
#endif
}

