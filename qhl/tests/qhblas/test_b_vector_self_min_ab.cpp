/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_b_vector_self_min_ab.c

@brief
    Accuracy test for qhblas_hvx_b_vector_self_min_ab (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_b_vector_self_min_ab(int8_t *input, int8_t *minimum, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_b_vector_self_min_ab(input, minimum, size);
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

static int8_t generate_ref_output(const int8_t *in, size_t len)
{
    int8_t min_val = in[0];
    for (size_t i = 1; i < len; ++i)
        if (in[i] < min_val) min_val = in[i];
    return min_val;
}

static int8_t input_arr[ARR_LEN];
static int8_t output;

TEST(BVectorSelfMinAbTest, InvalidInputs)
{
    srand(12345);
    fill_random_input(input_arr, ARR_LEN);

    EXPECT_EQ(qhl_b_vector_self_min_ab(input_arr, &output, 0),       -1);
    EXPECT_EQ(qhl_b_vector_self_min_ab(input_arr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_b_vector_self_min_ab(input_arr, nullptr, 0),       -1);
    EXPECT_EQ(qhl_b_vector_self_min_ab(nullptr,   &output, ARR_LEN), -1);
    EXPECT_EQ(qhl_b_vector_self_min_ab(nullptr,   &output, 0),       -1);
    EXPECT_EQ(qhl_b_vector_self_min_ab(nullptr,   nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_b_vector_self_min_ab(nullptr,   nullptr, 0),       -1);
}

TEST(BVectorSelfMinAbTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr, ARR_LEN);
    const int8_t ref = generate_ref_output(input_arr, ARR_LEN);

    EXPECT_EQ(qhl_b_vector_self_min_ab(input_arr, &output, ARR_LEN), 0);
    EXPECT_EQ(output, ref);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_b_vector_self_min_ab\n";
    return 0;
#endif
}

