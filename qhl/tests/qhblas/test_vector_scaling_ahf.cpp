/**=============================================================================
@file
    test_vector_scaling_ahf.c

@brief
    Accuracy test for qhblas_hvx_vector_scaling_ahf (vector) function

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_vector_scaling_ahf(__fp16 *input, __fp16 *scale_factor,
                                       __fp16 *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_vector_scaling_ahf(input, scale_factor, output, size);
#else
    return 0;
#endif
}

#define ARR_LEN 1024

static const float ranges[][2] = {
    { -1000.0f, -100.0f },
    {  -100.0f,  100.0f },
    {   100.0f, 1000.0f }
};

static __fp16 input_arr[ARR_LEN];
static __fp16 scale_factor = static_cast<__fp16>(0.3f);
static __fp16 output_arr[ARR_LEN];

static void fill_random_fp16(__fp16 *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        arr[i] = static_cast<__fp16>(lo + (static_cast<double>(rand()) /
                                           static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

TEST(VectorScalingAhfTest, InvalidInputs)
{
    srand(12345);
    fill_random_fp16(input_arr, ARR_LEN);

    EXPECT_EQ(qhl_vector_scaling_ahf(input_arr, &scale_factor, output_arr,  0),       -1);
    EXPECT_EQ(qhl_vector_scaling_ahf(input_arr, &scale_factor, nullptr,     ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_scaling_ahf(input_arr, &scale_factor, nullptr,     0),       -1);
    EXPECT_EQ(qhl_vector_scaling_ahf(nullptr,   &scale_factor, output_arr,  ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_scaling_ahf(nullptr,   &scale_factor, output_arr,  0),       -1);
    EXPECT_EQ(qhl_vector_scaling_ahf(nullptr,   &scale_factor, nullptr,     ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_scaling_ahf(nullptr,   &scale_factor, nullptr,     0),       -1);
}

TEST(VectorScalingAhfTest, ValidInputs)
{
    srand(12345);
    fill_random_fp16(input_arr, ARR_LEN);

    memset(output_arr, 0, sizeof(__fp16) * ARR_LEN);
    EXPECT_EQ(qhl_vector_scaling_ahf(input_arr, &scale_factor, output_arr, ARR_LEN), 0);

    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        float ref = static_cast<float>(input_arr[i]) * static_cast<float>(scale_factor);
        EXPECT_NEAR(static_cast<float>(output_arr[i]), ref, 0.5f)
            << "Mismatch at index " << i;
    }
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
  #if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79
    return RUN_ALL_TESTS();
  #else
    std::cout << "HVX float not supported for this architecture\n";
    return 0;
  #endif
#else
    std::cout << "No scalar kernel supported for qhl_vector_scaling_ahf\n";
    return 0;
#endif
}
