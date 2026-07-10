/**=============================================================================
@file
    test_hf_vector_norm_ahf.c

@brief
    Accuracy test for qhblas_hvx_hf_vector_norm_ahf (vector) function

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include "qhmath.h"

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_hf_vector_norm_ahf(__fp16 *input, __fp16 *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_hf_vector_norm_ahf(input, output, size);
#else
    return 0;
#endif
}

#define ARR_LEN 1024

static const float ranges[][2] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static __fp16 input_arr[ARR_LEN];
static __fp16 output;

static void fill_random_input(__fp16 *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const double lo = ranges[i % num_ranges][0];
        const double hi = ranges[i % num_ranges][1];
        arr[i] = static_cast<__fp16>(lo + (static_cast<double>(rand()) /
                                           static_cast<double>(RAND_MAX)) * (hi - lo));
    }
}

static float generate_ref_output(uint32_t size)
{
    float sum_sq = 0.0f;
    for (uint32_t i = 0; i < size; ++i) {
        float v = static_cast<float>(input_arr[i]);
        sum_sq += v * v;
    }
    return qhmath_sqrt_f(sum_sq);
}

TEST(HfVectorNormAhfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_hf_vector_norm_ahf(input_arr, &output, 0),       -1);
    EXPECT_EQ(qhl_hf_vector_norm_ahf(input_arr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_hf_vector_norm_ahf(input_arr, nullptr, 0),       -1);
    EXPECT_EQ(qhl_hf_vector_norm_ahf(nullptr,   &output, ARR_LEN), -1);
    EXPECT_EQ(qhl_hf_vector_norm_ahf(nullptr,   &output, 0),       -1);
    EXPECT_EQ(qhl_hf_vector_norm_ahf(nullptr,   nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_hf_vector_norm_ahf(nullptr,   nullptr, 0),       -1);
}

TEST(HfVectorNormAhfTest, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr, ARR_LEN);
    const float ref = generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_hf_vector_norm_ahf(input_arr, &output, ARR_LEN), 0);
    EXPECT_NEAR(static_cast<float>(output), ref, 0.3f);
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
    std::cout << "No scalar kernel supported for qhl_hf_vector_norm_ahf\n";
    return 0;
#endif
}
