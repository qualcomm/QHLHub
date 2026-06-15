#if RUN_ON_HVX == 1
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <cstdint>
#include <cmath>

#include "qhmath.h"
#include "qhblas_hvx.h"
#include "qhblas_test.h"

#define M 300
#define TOLERANCE 0.001f

static float input_mtx1[M * M];
static float output[M * M];
static float ref_output[M * M];

// === Functions preserved from your C file ===

// generate m by m symmetric positive definite matrix
inline static void generate_input(uint32_t m)
{
    float lo = 1.0f;
    float hi = 2.0f;
    float random_value = 0;

    for (size_t i = 0; i < m; i++)
    {
        for (size_t j = 0; j < m; j++)
        {
            if (j <= i)
            {
                random_value = (float)(lo + (hi - lo) * ((float)rand() / (float)RAND_MAX));
                if (j == i)
                    random_value *= (i + m);
                input_mtx1[i * m + j] = random_value;
                input_mtx1[j * m + i] = random_value;
            }
        }
    }
}

float dotprod(float *a, float *b, int begin, int end)
{
    float sum = 0;
    for (int i = begin; i < end; ++i)
    {
        sum += a[i] * b[i];
    }
    return sum;
}

inline static void generate_ref_output(uint32_t m)
{
    for (int i = 0; i < m; ++i)
    {
        for (int j = 0; j < (i + 1); ++j)
        {
            float sum = dotprod(&ref_output[i * m], &ref_output[j * m], 0, j);

            if (i == j)
            {
                ref_output[i * m + j] = qhmath_sqrt_f(input_mtx1[i * m + i] - sum);
            }
            else
            {
                ref_output[i * m + j] = (1.0f / ref_output[j * m + j]) * (input_mtx1[i * m + j] - sum);
            }
        }
    }
}

// === GoogleTest Fixture ===
class HVXCholeskyTest : public ::testing::Test {
protected:
    void SetUp() override {
        memset(input_mtx1, 0, sizeof(input_mtx1));
        memset(output, 0, sizeof(output));
        memset(ref_output, 0, sizeof(ref_output));
    }
    void TearDown() override {
        // nothing to free, arrays are static
    }
};

// === Test Case ===
TEST_F(HVXCholeskyTest, Accuracy) {
    generate_input(M);
    generate_ref_output(M);

    qhblas_hvx_cholesky_decomposition_af(input_mtx1, output, M);

    for (uint32_t j = 0; j < M * M; ++j)
    {
        float error = std::fabs(ref_output[j] - output[j]);
        EXPECT_LE(error, TOLERANCE)
            << "Mismatch at index " << j
            << " : got " << output[j]
            << " expected " << ref_output[j];
    }
}

// === GTest main ===
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#else
#include <gtest/gtest.h>
TEST(HVXCholeskyTest, NotSupported) {
    GTEST_SKIP() << "HVX float is not supported for this architecture.";
}
#endif
#else
int main() { return 0; }
#endif
