/**=============================================================================
@file
    test_vector_scaling_ah.c

@brief
    Accuracy test for qhblas_vector_scaling_ah (scalar) function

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
#include "qhmath.h"
#if (RUN_ON_HVX != 1)
#include "qhblas.h"
#else
#define int16_a8_t __attribute__ ((__aligned__(8))) int16_t  
#endif

static int32_t qhl_vector_scaling_ah(int16_a8_t *input, int16_t scale_factor,
                                      int16_a8_t *output, uint32_t size) {
    #if (RUN_ON_HVX != 1)
    return qhblas_vector_scaling_ah(input, scale_factor, output, size);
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

static const int16_t scale_factor = static_cast<int16_t>(0.3f * 32768);

static int16_a8_t input_arr[ARR_LEN];
static int16_a8_t output_arr[ARR_LEN];
static int16_a8_t ref_output[ARR_LEN];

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
    for (uint32_t i = 0; i < size; ++i) {
        int32_t prod    = static_cast<int32_t>(input_arr[i]) * static_cast<int32_t>(scale_factor);
        int32_t shifted = (prod << 1) + 0x8000;
        ref_output[i] = static_cast<int16_t>(shifted >> 16);
    }
}

TEST(VectorScalingAhTest, InvalidInputs)
{
    EXPECT_EQ(qhl_vector_scaling_ah(input_arr, scale_factor, output_arr, 0),       -1);
    EXPECT_EQ(qhl_vector_scaling_ah(input_arr, scale_factor, nullptr,    ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_scaling_ah(input_arr, scale_factor, nullptr,    0),       -1);
    EXPECT_EQ(qhl_vector_scaling_ah(nullptr,   scale_factor, output_arr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_scaling_ah(nullptr,   scale_factor, output_arr, 0),       -1);
    EXPECT_EQ(qhl_vector_scaling_ah(nullptr,   scale_factor, nullptr,    ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_scaling_ah(nullptr,   scale_factor, nullptr,    0),       -1);
}

TEST(VectorScalingAhTest, ValidInputs)
{
    std::srand(12345);
    fill_random_input(input_arr, ARR_LEN);
    generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_vector_scaling_ah(input_arr, scale_factor, output_arr, ARR_LEN), 0);

    for (size_t i = 0; i < ARR_LEN; ++i)
        EXPECT_EQ(output_arr[i], ref_output[i]) << "Mismatch at index " << i;
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    std::cout << "No HVX kernel supported for qhl_vector_scaling_ah\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}
#ifdef __cplusplus
}
#endif
