/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_vector_add_aqf32.c

@brief
    Accuracy test for qhblas_hvx_vector_add_aqf32 (vector) function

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
typedef uint16_t qf16_t;
#endif

static int32_t qhl_vector_add_aqf32(qf32_t *input_1, qf32_t *input_2,
                                     qf32_t *output, uint32_t size) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_vector_add_aqf32(input_1, input_2, output, size);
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
    { -1000.0f, -100.0f },
    {  -100.0f,  100.0f },
    {   100.0f, 1000.0f }
};

static float  h_input1[ARR_LEN]  __attribute__((aligned(128)));
static float  h_input2[ARR_LEN]  __attribute__((aligned(128)));
static float  h_output[ARR_LEN]  __attribute__((aligned(128)));
static float  h_ref[ARR_LEN]     __attribute__((aligned(128)));
static qf32_t q_input1[ARR_LEN]  __attribute__((aligned(128)));
static qf32_t q_input2[ARR_LEN]  __attribute__((aligned(128)));
static qf32_t q_output[ARR_LEN]  __attribute__((aligned(128)));

static void fill_random_input(float *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    for (size_t i = 0; i < len; ++i) {
        const float lo = ranges[i % num_ranges][0];
        const float hi = ranges[i % num_ranges][1];
        arr[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }
}

static void generate_ref_output(uint32_t len)
{
    for (uint32_t i = 0; i < len; ++i)
        h_ref[i] = h_input1[i] + h_input2[i];
}

TEST(VectorAddAqf32Test, InvalidInputs)
{
    EXPECT_EQ(qhl_vector_add_aqf32(q_input1, q_input2, q_output, 0),       -1);
    EXPECT_EQ(qhl_vector_add_aqf32(nullptr,  q_input2, q_output, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_add_aqf32(q_input1, nullptr,  q_output, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_add_aqf32(q_input1, q_input2, nullptr,  ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_add_aqf32(nullptr,  nullptr,  nullptr,  0),       -1);
}

TEST(VectorAddAqf32Test, ValidInputs)
{
    srand(12345);
    fill_random_input(h_input1, ARR_LEN);
    fill_random_input(h_input2, ARR_LEN);
    generate_ref_output(ARR_LEN);

    qhl_aqf32_convert_asf(h_input1, q_input1, ARR_LEN);
    qhl_aqf32_convert_asf(h_input2, q_input2, ARR_LEN);
    memset(q_output, 0, sizeof(qf32_t) * ARR_LEN);

    EXPECT_EQ(qhl_vector_add_aqf32(q_input1, q_input2, q_output, ARR_LEN), 0);

    qhl_asf_convert_aqf32(q_output, h_output, ARR_LEN);

    for (uint32_t i = 0; i < ARR_LEN; ++i)
        EXPECT_LE(std::fabs(h_ref[i] - h_output[i]), TOLERANCE)
            << "Mismatch at index " << i;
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
    std::cout << "No scalar kernel supported for qhl_vector_add_aqf32\n";
    return 0;
#endif
}
