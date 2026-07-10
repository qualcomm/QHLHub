/**=============================================================================
@file
    test_vector_norm_ah.c

@brief
    Accuracy test for qhblas_h_vector_norm_ah (scalar) function

Copyright (c) 2019 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>

#if RUN_ON_HVX != 1
#ifdef __cplusplus
extern "C" {
#endif
#include "qhmath.h"
#include "qhblas.h"
#ifdef __cplusplus
}
#endif

static int32_t qhl_h_vector_norm_ah(int16_a8_t *input, int32_t *output, uint32_t size) {
    return qhblas_h_vector_norm_ah(input, output, size);
}

#define ARR_LEN 128

static const int16_t ranges[][2] = {
    { INT16_MIN,                   static_cast<int16_t>(-1000) },
    { static_cast<int16_t>(-1000), static_cast<int16_t>( -100) },
    { static_cast<int16_t>( -100), static_cast<int16_t>(  100) },
    { static_cast<int16_t>(  100), static_cast<int16_t>( 1000) },
    { static_cast<int16_t>( 1000), INT16_MAX                   }
};

static int16_a8_t input_arr[ARR_LEN];
static int32_t    output_scalar;
static int32_t    ref_scalar;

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
        acc += static_cast<int64_t>(input_arr[i]) * static_cast<int64_t>(input_arr[i]);
    acc <<= 1;
    float norm_f = qhmath_sqrt_f(static_cast<float>(acc) / 2147483648.0f)
                   * static_cast<float>(1 << 16);
    int32_t result = static_cast<int32_t>(norm_f);
    if ((norm_f - result) >= 0.5f) ++result;
    ref_scalar = result;
}

TEST(HVectorNormAhTest, InvalidInputs)
{
    EXPECT_EQ(qhl_h_vector_norm_ah(input_arr, &output_scalar, 0),       -1);
    EXPECT_EQ(qhl_h_vector_norm_ah(input_arr, nullptr,        ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_norm_ah(input_arr, nullptr,        0),       -1);
    EXPECT_EQ(qhl_h_vector_norm_ah(nullptr,   &output_scalar, ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_norm_ah(nullptr,   &output_scalar, 0),       -1);
    EXPECT_EQ(qhl_h_vector_norm_ah(nullptr,   nullptr,        ARR_LEN), -1);
    EXPECT_EQ(qhl_h_vector_norm_ah(nullptr,   nullptr,        0),       -1);
}

TEST(HVectorNormAhTest, ValidInputs)
{
    std::srand(12345);
    fill_random_input(input_arr, ARR_LEN);
    generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_h_vector_norm_ah(input_arr, &output_scalar, ARR_LEN), 0);
    EXPECT_EQ(output_scalar, ref_scalar);
}

#endif // RUN_ON_HVX != 1

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    std::cout << "No HVX kernel supported for qhl_h_vector_norm_ah\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}
