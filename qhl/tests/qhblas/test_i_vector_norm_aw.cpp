/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_i_vector_norm_aw.c

@brief
    Accuracy test for qhblas_hvx_i_vector_norm_aw (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_i_vector_norm_aw(int32_t *input, int64_t *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_i_vector_norm_aw(input, output, size);
#else
    return 0;
#endif
}

#define ARR_LEN 1024

static const int32_t ranges[][2] = {
    { INT32_MIN,  -10000    },
    { -10000,      -1000    },
    {  -1000,       1000    },
    {   1000,      10000    },
    {  10000,  INT32_MAX    }
};

static int32_t input_arr[ARR_LEN];
static int64_t output;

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

static int64_t generate_ref_output(uint32_t size)
{
    double out_double, out_double_sqrt;
    int64_t ref_output = 0;

    for (uint32_t i = 0; i < size; ++i)
        ref_output += (int64_t)input_arr[i] * (int64_t)input_arr[i];

    ref_output <<= 1;
    out_double = (double)ref_output / (double)9223372036854775808LLU;
    out_double_sqrt = sqrt(out_double) * (double)9223372036854775808LLU;
    return (int64_t)out_double_sqrt;
}

TEST(IVectorNormAwTest, InvalidInputs)
{
    srand(12345);
    fill_random_input(input_arr, ARR_LEN);

    EXPECT_EQ(qhl_i_vector_norm_aw(input_arr, &output, 0),       -1);
    EXPECT_EQ(qhl_i_vector_norm_aw(input_arr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_i_vector_norm_aw(input_arr, nullptr, 0),       -1);
    EXPECT_EQ(qhl_i_vector_norm_aw(nullptr,   &output, ARR_LEN), -1);
    EXPECT_EQ(qhl_i_vector_norm_aw(nullptr,   &output, 0),       -1);
    EXPECT_EQ(qhl_i_vector_norm_aw(nullptr,   nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_i_vector_norm_aw(nullptr,   nullptr, 0),       -1);
}

TEST(IVectorNormAwTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr, ARR_LEN);
    const int64_t ref = generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_i_vector_norm_aw(input_arr, &output, ARR_LEN), 0);
    EXPECT_EQ(output, ref);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_i_vector_norm_aw\n";
    return 0;
#endif
}
