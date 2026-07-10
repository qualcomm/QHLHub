/**=============================================================================
@file
    test_vector_hadamard_acf.c

@brief
    Accuracy test for qhblas_vector_hadamard_acf (scalar) function

Copyright (c) 2019 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>

#include <complex.h>
#ifdef __cplusplus
extern "C" {
#endif
#include "qhmath.h"
#if RUN_ON_HVX != 1
#include "qhblas.h"
#else
#include "qhcomplex.h"
#define cfloat_a8_t __attribute__ ((__aligned__(8))) float complex 
#endif // RUN_ON_HVX != 1

static int32_t qhl_vector_hadamard_acf(cfloat_a8_t *input_1, cfloat_a8_t *input_2,
                                        cfloat_a8_t *output, uint32_t size) {
#if (RUN_ON_HVX != 1)
    return qhblas_vector_hadamard_acf(input_1, input_2, output, size);
#else
    return 0;
#endif
}

#define ARR_LEN 128

static const float ranges[][2] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static cfloat_a8_t input_arr1[ARR_LEN];
static cfloat_a8_t input_arr2[ARR_LEN];
static cfloat_a8_t output_arr[ARR_LEN];
static cfloat_a8_t ref_output[ARR_LEN];

static inline float cf_real(float _Complex z) { return __real__ z; }
static inline float cf_imag(float _Complex z) { return __imag__ z; }

static void fill_random_input(cfloat_a8_t *arr, size_t len)
{
    const size_t num_ranges = sizeof(ranges) / sizeof(ranges[0]);
    const size_t seg_len = (len / num_ranges) ? (len / num_ranges) : 1;
    for (size_t i = 0; i < len; ++i) {
        size_t seg = i / seg_len;
        if (seg >= num_ranges) seg = num_ranges - 1;
        float lo = ranges[seg][0];
        float hi = ranges[seg][1];
        float re = lo + (hi - lo) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
        float im = lo + (hi - lo) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
        arr[i] = re + im * I;
    }
}

static void generate_ref_output(uint32_t size)
{
    for (uint32_t i = 0; i < size; ++i)
        ref_output[i] = input_arr1[i] * input_arr2[i];
}

TEST(VectorHadamardAcfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_vector_hadamard_acf(input_arr1,  input_arr2,  output_arr, 0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(input_arr1,  input_arr2,  nullptr,    ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(input_arr1,  input_arr2,  nullptr,    0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(input_arr1,  nullptr,     output_arr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(input_arr1,  nullptr,     output_arr, 0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(input_arr1,  nullptr,     nullptr,    ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(input_arr1,  nullptr,     nullptr,    0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(nullptr,     input_arr2,  output_arr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(nullptr,     input_arr2,  output_arr, 0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(nullptr,     input_arr2,  nullptr,    ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(nullptr,     input_arr2,  nullptr,    0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(nullptr,     nullptr,     output_arr, ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(nullptr,     nullptr,     output_arr, 0),       -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(nullptr,     nullptr,     nullptr,    ARR_LEN), -1);
    EXPECT_EQ(qhl_vector_hadamard_acf(nullptr,     nullptr,     nullptr,    0),       -1);
}

TEST(VectorHadamardAcfTest, ValidInputs)
{
    std::srand(12345);
    fill_random_input(input_arr1, ARR_LEN);
    fill_random_input(input_arr2, ARR_LEN);
    generate_ref_output(ARR_LEN);

    EXPECT_EQ(qhl_vector_hadamard_acf(input_arr1, input_arr2, output_arr, ARR_LEN), 0);

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(cf_real(output_arr[i]), cf_real(ref_output[i]), 1e-6f) << "Real index " << i;
        EXPECT_NEAR(cf_imag(output_arr[i]), cf_imag(ref_output[i]), 1e-6f) << "Imag index " << i;
    }
}


int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
    std::cout << "No HVX kernel supported for qhl_vector_hadamard_acf\n";
    return 0;
#else
    return RUN_ALL_TESTS();
#endif
}
#ifdef __cplusplus
}
#endif
