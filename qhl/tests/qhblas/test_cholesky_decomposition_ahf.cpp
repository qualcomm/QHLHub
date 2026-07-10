/**=============================================================================
@file
    test_cholesky_decomposition_ahf.c

@brief
    Accuracy test for qhblas_hvx_cholesky_decomposition_ahf (vector) function

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include "qhmath.h"

#if RUN_ON_HVX == 1
#include "qhblas_hvx.h"
#endif

static int32_t qhl_cholesky_decomposition_ahf(__fp16 *restrict input_matrix,
                                               __fp16 *restrict output, uint32_t m) {
#if (RUN_ON_HVX == 1)
    return qhblas_hvx_cholesky_decomposition_ahf(input_matrix, output, m);
#else
    return 0;
#endif
}

#define M         300
#define TOLERANCE 0.05f

static __fp16 input_mtx[M * M];
static __fp16 output_mtx[M * M];
static __fp16 ref_mtx[M * M];

static void generate_input(uint32_t m)
{
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j < m; ++j) {
            if (j <= i) {
                float rnd = 1.0f + (static_cast<float>(rand()) /
                                    static_cast<float>(RAND_MAX));
                __fp16 val = static_cast<__fp16>(rnd);
                if (j == i)
                    val = static_cast<__fp16>(static_cast<float>(val) * (i + m));
                input_mtx[i * m + j] = val;
                input_mtx[j * m + i] = val;
            }
        }
    }
}

static void generate_ref_output(uint32_t m)
{
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j <= i; ++j) {
            float sum = 0.0f;
            for (uint32_t k = 0; k < j; ++k)
                sum += static_cast<float>(ref_mtx[i * m + k]) *
                       static_cast<float>(ref_mtx[j * m + k]);
            if (i == j)
                ref_mtx[i * m + j] = static_cast<__fp16>(
                    qhmath_sqrt_f(static_cast<float>(input_mtx[i * m + i]) - sum));
            else
                ref_mtx[i * m + j] = static_cast<__fp16>(
                    (1.0f / static_cast<float>(ref_mtx[j * m + j])) *
                    (static_cast<float>(input_mtx[i * m + j]) - sum));
        }
    }
}

TEST(CholeskyDecompositionAhfTest, InvalidInputs)
{
    EXPECT_EQ(qhl_cholesky_decomposition_ahf(input_mtx, output_mtx, 0), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_ahf(input_mtx, nullptr,    4), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_ahf(input_mtx, nullptr,    0), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_ahf(nullptr,   output_mtx, 4), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_ahf(nullptr,   output_mtx, 0), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_ahf(nullptr,   nullptr,    4), -1);
    EXPECT_EQ(qhl_cholesky_decomposition_ahf(nullptr,   nullptr,    0), -1);
}

TEST(CholeskyDecompositionAhfTest, ValidInputs)
{
    srand(12345);
    generate_input(M);
    memset(ref_mtx,    0, M * M * sizeof(__fp16));
    memset(output_mtx, 0, M * M * sizeof(__fp16));
    generate_ref_output(M);

    EXPECT_EQ(qhl_cholesky_decomposition_ahf(input_mtx, output_mtx, M), 0);

    for (uint32_t idx = 0; idx < M * M; ++idx) {
        float ref = static_cast<float>(ref_mtx[idx]);
        float out = static_cast<float>(output_mtx[idx]);
        EXPECT_LE(std::fabs(ref - out), TOLERANCE) << "Mismatch at index " << idx;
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
    std::cout << "No scalar kernel supported for qhl_cholesky_decomposition_ahf\n";
    return 0;
#endif
}
