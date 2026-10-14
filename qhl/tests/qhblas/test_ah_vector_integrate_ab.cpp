/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_ab_vector_integrate_ah.c

@brief
    Accuracy test for qhblas_hvx_ah_vector_integrate_ab (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_ah_vector_integrate_ab(int8_t *input, int16_t *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_ah_vector_integrate_ab(input, output, size);
#else
    return 0;
#endif
}

#define ARR_LEN 1024

static const int8_t ranges[][2] = {
    {  INT8_MIN, -100       },
    { -100,        100       },
    {  100,        INT8_MAX }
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

static void generate_ref_output(const int8_t *in, int16_t *ref, size_t len)
{
    int16_t sum = 0;
    for (size_t i = 0; i < len; ++i) {
        sum += static_cast<int16_t>(in[i]);
        ref[i] = sum;
    }
}

static int8_t  input_arr[ARR_LEN];
static int16_t output[ARR_LEN];
static int16_t ref_output[ARR_LEN];

TEST(AhVectorIntegrateAbTest, InvalidInputs)
{
    srand(12345);
    fill_random_input(input_arr, ARR_LEN);

    EXPECT_EQ(qhl_ah_vector_integrate_ab(input_arr, output,  0),       -1);
    EXPECT_EQ(qhl_ah_vector_integrate_ab(input_arr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_ah_vector_integrate_ab(input_arr, nullptr, 0),       -1);
    EXPECT_EQ(qhl_ah_vector_integrate_ab(nullptr,   output,  ARR_LEN), -1);
    EXPECT_EQ(qhl_ah_vector_integrate_ab(nullptr,   output,  0),       -1);
    EXPECT_EQ(qhl_ah_vector_integrate_ab(nullptr,   nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_ah_vector_integrate_ab(nullptr,   nullptr, 0),       -1);
}

TEST(AhVectorIntegrateAbTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr, ARR_LEN);
    generate_ref_output(input_arr, ref_output, ARR_LEN);

    EXPECT_EQ(qhl_ah_vector_integrate_ab(input_arr, output, ARR_LEN), 0);

    for (size_t i = 0; i < ARR_LEN; ++i)
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    return RUN_ALL_TESTS();
#else
    std::cout << "No scalar kernel supported for qhl_ah_vector_integrate_ab\n";
    return 0;
#endif
}
