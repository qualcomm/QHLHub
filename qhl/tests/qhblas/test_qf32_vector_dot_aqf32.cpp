/**=============================================================================
@file
    test_qf32_vector_dot_aqf32.c

@brief
    Accuracy test for qhblas_hvx_qf32_vector_dot_aqf32 (vector) function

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

static int32_t qhl_qf32_vector_dot_aqf32(qf32_t *input_1, qf32_t *input_2,
                                          qf32_t *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_qf32_vector_dot_aqf32(input_1, input_2, output, size);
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

static const float ranges[][2] = {
    { -1.0f,   -1.0f   },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static float  h_input1[ARR_LEN]  __attribute__((aligned(128)));
static float  h_input2[ARR_LEN]  __attribute__((aligned(128)));
static float  h_output[1]        __attribute__((aligned(128)));
static qf32_t q_input1[ARR_LEN]  __attribute__((aligned(128)));
static qf32_t q_input2[ARR_LEN]  __attribute__((aligned(128)));
static qf32_t q_output[1]        __attribute__((aligned(128)));

static void fill_random_input(float *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const float lo = ranges[i % num_ranges][0];
        const float hi = ranges[i % num_ranges][1];
        arr[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }
}

static float generate_ref_output(uint32_t len)
{
    float ref = 0.0f;
    for (uint32_t i = 0; i < len; ++i)
        ref += h_input1[i] * h_input2[i];
    return ref;
}

TEST(Qf32VectorDotAqf32Test, InvalidInputs)
{
    EXPECT_EQ(qhl_qf32_vector_dot_aqf32(q_input1, q_input2, q_output, 0),       -1);
    EXPECT_EQ(qhl_qf32_vector_dot_aqf32(nullptr,  q_input2, q_output, ARR_LEN), -1);
    EXPECT_EQ(qhl_qf32_vector_dot_aqf32(q_input1, nullptr,  q_output, ARR_LEN), -1);
    EXPECT_EQ(qhl_qf32_vector_dot_aqf32(q_input1, q_input2, nullptr,  ARR_LEN), -1);
    EXPECT_EQ(qhl_qf32_vector_dot_aqf32(nullptr,  nullptr,  nullptr,  0),       -1);
}

TEST(Qf32VectorDotAqf32Test, ValidInputs)
{
    srand(12345);
    fill_random_input(h_input1, ARR_LEN);
    fill_random_input(h_input2, ARR_LEN);
    const float ref = generate_ref_output(ARR_LEN);

    qhl_aqf32_convert_asf(h_input1, q_input1, ARR_LEN);
    qhl_aqf32_convert_asf(h_input2, q_input2, ARR_LEN);
    q_output[0] = 0;

    EXPECT_EQ(qhl_qf32_vector_dot_aqf32(q_input1, q_input2, q_output, ARR_LEN), 0);

    qhl_asf_convert_aqf32(q_output, h_output, 1);

    EXPECT_LE(std::fabs(h_output[0] - ref), TOLERANCE)
        << "got=" << h_output[0] << " ref=" << ref;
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
    std::cout << "No scalar kernel supported for qhl_qf32_vector_dot_aqf32\n";
    return 0;
#endif
}
