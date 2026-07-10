/**=============================================================================
@file
    test_forward_substitution_aqf32.c

@brief
    Accuracy test for qhblas_hvx_forward_substitution_aqf32 (vector) function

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

static int32_t qhl_forward_substitution_aqf32(qf32_t *restrict input1,
                                               qf32_t *restrict input2,
                                               qf32_t *restrict output, uint32_t m) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_forward_substitution_aqf32(input1, input2, output, m);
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

static int32_t qhl_cholesky_decomposition_af(float *restrict input_matrix,
                                              float *restrict output, uint32_t m) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_cholesky_decomposition_af(input_matrix, output, m);
#else
    return 0;
#endif
}

#define M         300
#define TOLERANCE 0.1f

static float  h_mtx1[M * M]    __attribute__((aligned(128)));
static float  h_vec2[M]        __attribute__((aligned(128)));
static float  h_output[M]      __attribute__((aligned(128)));
static float  h_ref[M]         __attribute__((aligned(128)));
static qf32_t q_mtx1[M * M]    __attribute__((aligned(128)));
static qf32_t q_vec2[M]        __attribute__((aligned(128)));
static qf32_t q_output[M]      __attribute__((aligned(128)));

static void generate_input(uint32_t m)
{
    const float lo = 1.0f, hi = 2.0f;
    float *temp = static_cast<float *>(malloc(sizeof(float) * m * m));
    for (uint32_t i = 0; i < m; ++i)
        for (uint32_t j = 0; j <= i; ++j) {
            float v = lo + (hi - lo) * (static_cast<float>(rand()) / static_cast<float>(RAND_MAX));
            if (j == i) v *= static_cast<float>(i + m);
            temp[i * m + j] = v;
            temp[j * m + i] = v;
        }
    qhl_cholesky_decomposition_af(temp, h_mtx1, m);
    for (uint32_t i = 0; i < m; ++i)
        h_vec2[i] = lo + (hi - lo) * (static_cast<float>(rand()) / static_cast<float>(RAND_MAX));
    free(temp);
}

static void generate_ref_output(uint32_t m)
{
    for (uint32_t i = 0; i < m; ++i) {
        float s = 0.0f;
        for (uint32_t j = 0; j < i; ++j)
            s += h_mtx1[i * m + j] * h_ref[j];
        h_ref[i] = (h_vec2[i] - s) / h_mtx1[i * m + i];
    }
}

TEST(ForwardSubstitutionAqf32Test, InvalidInputs)
{
    EXPECT_EQ(qhl_forward_substitution_aqf32(q_mtx1,  q_vec2,   q_output,  0), -1);
    EXPECT_EQ(qhl_forward_substitution_aqf32(q_mtx1,  q_vec2,   nullptr,   M), -1);
    EXPECT_EQ(qhl_forward_substitution_aqf32(q_mtx1,  nullptr,  q_output,  M), -1);
    EXPECT_EQ(qhl_forward_substitution_aqf32(nullptr, q_vec2,   q_output,  M), -1);
    EXPECT_EQ(qhl_forward_substitution_aqf32(nullptr, nullptr,  nullptr,   0), -1);
}

TEST(ForwardSubstitutionAqf32Test, ValidInputs)
{
    srand(12345);
    generate_input(M);
    memset(h_ref, 0, sizeof(h_ref));
    generate_ref_output(M);

    qhl_aqf32_convert_asf(h_mtx1, q_mtx1, M * M);
    qhl_aqf32_convert_asf(h_vec2, q_vec2, M);
    memset(q_output, 0, sizeof(q_output));

    EXPECT_EQ(qhl_forward_substitution_aqf32(q_mtx1, q_vec2, q_output, M), 0);

    qhl_asf_convert_aqf32(q_output, h_output, M);

    for (uint32_t i = 0; i < M; ++i)
        EXPECT_LE(std::fabs(h_output[i] - h_ref[i]), TOLERANCE)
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
    std::cout << "No scalar kernel supported for qhl_forward_substitution_aqf32\n";
    return 0;
#endif
}
