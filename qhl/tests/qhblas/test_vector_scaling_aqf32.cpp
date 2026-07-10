/**=============================================================================
@file
    test_vector_scaling_aqf32.cpp

@brief
    Accuracy test for qhblas_hvx_vector_scaling_aqf32 (vector) function

Copyright (c) 2021 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#include "qhmath_hvx.h"
#else
typedef uint32_t qf32_t;
#endif

static int32_t qhl_vector_scaling_aqf32(qf32_t *input, qf32_t scale_factor,
                                         qf32_t *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_vector_scaling_aqf32(input, scale_factor, output, size);
#else
    return 0;
#endif
}

static int32_t qhl_aqf32_convert_asf(float *x, qf32_t *qy, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_aqf32_convert_asf(x, qy, n);
#else
    return 0;
#endif
}

static int32_t qhl_asf_convert_aqf32(qf32_t *x, float *qy, uint32_t n) {
#if (RUN_ON_HVX == 1)
    return qhmath_hvx_asf_convert_aqf32(x, qy, n);
#else
    return 0;
#endif
}

#define ARR_LEN   1024
#define TOLERANCE 0.1f

static const float ranges[][2] =
{
    { -1000.0f, -100.0f },
    {  -100.0f,  100.0f },
    {   100.0f, 1000.0f }
};


static float   ref_output[ARR_LEN];

static float   input_arr[ARR_LEN]         __attribute__((aligned(128)));
static float   scale_factor[32]           __attribute__((aligned(128)));
static float   output[ARR_LEN]            __attribute__((aligned(128)));
static qf32_t  input_arr_qf32[ARR_LEN]   __attribute__((aligned(128)));
static qf32_t  scale_factor_qf32[32]     __attribute__((aligned(128)));
static qf32_t  output_qf32[ARR_LEN]      __attribute__((aligned(128)));
static qf32_t  q_in[ARR_LEN]             __attribute__((aligned(128)));
static qf32_t  q_out[ARR_LEN]            __attribute__((aligned(128)));
static qf32_t  q_sf[32]                  __attribute__((aligned(128)));

static void fill_random_input(float *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const float lo = ranges[i % num_ranges][0];
        const float hi = ranges[i % num_ranges][1];
        arr[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }
}

static void generate_ref_output(uint32_t size)
{
    for (uint32_t i = 0; i < size; ++i)
        ref_output[i] = input_arr[i] * scale_factor[0];
}

TEST(VectorScalingAqf32Test, InvalidInputs)
{
    EXPECT_EQ(qhl_vector_scaling_aqf32(q_in,    q_sf[0], q_out,   0),       -1);
    EXPECT_EQ(qhl_vector_scaling_aqf32(q_in,    q_sf[0], nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_scaling_aqf32(q_in,    q_sf[0], nullptr, 0),       -1);
    EXPECT_EQ(qhl_vector_scaling_aqf32(nullptr, q_sf[0], q_out,   ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_scaling_aqf32(nullptr, q_sf[0], q_out,   0),       -1);
    EXPECT_EQ(qhl_vector_scaling_aqf32(nullptr, q_sf[0], nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_scaling_aqf32(nullptr, q_sf[0], nullptr, 0),       -1);
}

TEST(VectorScalingAqf32Test, ValidInputs)
{
    srand(12345);
    fill_random_input(input_arr, ARR_LEN);
    scale_factor[0] = 0.3f;
    generate_ref_output(ARR_LEN);

    qhl_aqf32_convert_asf(input_arr,    input_arr_qf32,    ARR_LEN);
    qhl_aqf32_convert_asf(scale_factor, scale_factor_qf32, 1);
    memset(output_qf32, 0, sizeof(qf32_t) * ARR_LEN);
  float error;
    //uint32_t pass = 0;
    uint32_t fail = 0;
    EXPECT_EQ(qhl_vector_scaling_aqf32(input_arr_qf32, scale_factor_qf32[0], output_qf32, ARR_LEN), 0);

    qhl_asf_convert_aqf32(output_qf32, output, ARR_LEN);

    for (uint32_t j = 0; j < ARR_LEN; ++j)
    {
        error = ref_output[j] - output[j];
        if (error < 0) error = -error;
        if (error >  0.0001f)
        {
            std::cout<<"Error: input(x) = {"<<input_arr[j]<<", "<<"} <<*scale_factor";
            ++fail;
        }
        else
        {
            // ++pass;
        }
    }
    if(fail == 0){
            std::cout<<"Test case is PASSED\n";
    }else{
            std::cout<<"Test case is FAILED\n";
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
    std::cout << "No scalar kernel supported for qhl_vector_scaling_aqf32\n";
    return 0;
#endif
}
