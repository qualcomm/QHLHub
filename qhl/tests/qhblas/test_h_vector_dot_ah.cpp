/**=============================================================================
@file
    test_vector_dot_ah.c

@brief
    Accuracy test for qhblas_h_vector_dot_ah (scalar) function

Copyright (c) 2019 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>

#ifdef __cplusplus
extern "C" {
#endif
#if (RUN_ON_HVX != 1)
#include "qhmath.h"
#include "qhblas.h"
#else
#define int16_a8_t __attribute__ ((__aligned__(8))) int16_t  
#endif

static int32_t qhl_h_vector_dot_ah(int16_a8_t *input_1, int16_a8_t *input_2,
                                    int64_t *output, uint32_t size) {
    #if (RUN_ON_HVX != 1)
    return qhblas_h_vector_dot_ah(input_1, input_2, output, size);
    #else
    return 0;
    #endif
}

#define ARR_LEN 128

static const int16_t ranges[][2] = {
    { INT16_MIN,                   static_cast<int16_t>(-1000) },
    { static_cast<int16_t>(-1000), static_cast<int16_t>( -100) },
    { static_cast<int16_t>( -100), static_cast<int16_t>(  100) },
    { static_cast<int16_t>(  100), static_cast<int16_t>( 1000) },
    { static_cast<int16_t>( 1000), INT16_MAX                   }
};

static int16_a8_t input_arr1[ARR_LEN];
static int16_a8_t input_arr2[ARR_LEN];
static int64_t    output_scalar;
static int64_t    ref_scalar;

static void fill_random_input(int16_a8_t *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    const size_t seg_len = (len / num_ranges) ? (len / num_ranges) : 1;
    for (size_t i = 0; i < len; ++i) {
        size_t seg = i / seg_len;
        if (seg >= num_ranges) seg = num_ranges - 1;
        int16_t lo = ranges[seg][0];
        int16_t hi = ranges[seg][1];
        int32_t range = static_cast<int32_t>(hi) - static_cast<int32_t>(lo) + 1;
        arr[i] = static_cast<int16_t>(lo + (std::rand() % range));
    }
}

static void generate_ref_output(uint32_t size)
{
    int64_t acc = 0;
    for (uint32_t i = 0; i < size; ++i)
        acc += static_cast<int64_t>(input_arr1[i]) * static_cast<int64_t>(input_arr2[i]);
    ref_scalar = acc << 1;
}

TEST(HVectorDotAhTest, InvalidInputs)
{
    EXPECT_EQ(qhl_h_vector_dot_ah(input_arr1,  input_arr2,  &output_scalar, 0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(input_arr1,  input_arr2,  nullptr,        ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(input_arr1,  input_arr2,  nullptr,        0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(input_arr1,  nullptr,     &output_scalar, ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(input_arr1,  nullptr,     &output_scalar, 0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(input_arr1,  nullptr,     nullptr,        ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(input_arr1,  nullptr,     nullptr,        0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(nullptr,     input_arr2,  &output_scalar, ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(nullptr,     input_arr2,  &output_scalar, 0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(nullptr,     input_arr2,  nullptr,        ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(nullptr,     input_arr2,  nullptr,        0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(nullptr,     nullptr,     &output_scalar, ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(nullptr,     nullptr,     &output_scalar, 0),       -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(nullptr,     nullptr,     nullptr,        ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_dot_ah(nullptr,     nullptr,     nullptr,        0),       -1);
}

TEST(HVectorDotAhTest, ValidInputs)
{
    std::srand(12345);
    fill_random_input(input_arr1, ARR_LEN);
    fill_random_input(input_arr2, ARR_LEN);
    generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_h_vector_dot_ah(input_arr1, input_arr2, &output_scalar, ARR_LEN), 0);
    EXPECT_EQ(output_scalar, ref_scalar);
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    std::cout << "No HVX kernel supported for qhl_h_vector_dot_ah\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}
#ifdef __cplusplus
}
#endif
