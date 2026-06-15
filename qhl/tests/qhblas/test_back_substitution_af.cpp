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

static float *input_mtx1;
static float *input_mtx2;
static float *output;
static float *ref_output;

// === Functions preserved from your C file ===

void transpose(float *in, int row, int col)
{
    for(int i = 0; i < row; i++) {
        for(int j = 0; j < col; j++) {
            if(j>=i)
                continue;
            float temp = in[i*row+j];
            in[i*row+j] = in[j*row+i];
            in[j*row+i] = temp;
        }
    }
}

static void generate_input(uint32_t m)
{
    float lo = 1.0f;
    float hi = 2.0f;
    float random_value = 0;

    float *temp = (float*)malloc(sizeof(float)*M*M);

    for (size_t i = 0; i < m; i++)
    {
        for (size_t j = 0; j < m; j++)
        {
            if (j <= i)
            {
                random_value = (float)(lo + (hi - lo) * ((float)rand() / (float)RAND_MAX));
                if (j == i)
                    random_value *= (i + m);

                temp[i * m + j] = random_value;
                temp[j * m + i] = random_value;
            }
        }
    }

    qhblas_hvx_cholesky_decomposition_af(temp, input_mtx1, m);
    transpose(input_mtx1, m, m);

    for(size_t i = 0; i < m; i++) {
        random_value = (float)(lo + (hi - lo) * ((float)rand() / (float)RAND_MAX));
        input_mtx2[i] = random_value;
    }
    free(temp);
}

static void generate_ref_output(uint32_t m)
{
    float s;
    for(int i=m-1; i>=0; i--)
    {
        s=0;
        for(int j=i+1; j<m; j++)
        {
            s = s + input_mtx1[i*m + j]*ref_output[j];
        }
        ref_output[i]=(input_mtx2[i]-s)/input_mtx1[i*m + i];
    }
}

// === GoogleTest Fixture ===
class HVXBackSubstitutionTest : public ::testing::Test {
protected:
    void SetUp() override {
        input_mtx1 = (float*)malloc(sizeof(float) * M * M);
        input_mtx2 = (float*)malloc(sizeof(float) * M);
        output     = (float*)malloc(sizeof(float) * M);
        ref_output = (float*)malloc(sizeof(float) * M);
    }

    void TearDown() override {
        free(input_mtx1);
        free(input_mtx2);
        free(output);
        free(ref_output);
    }
};

// === Test Case ===
TEST_F(HVXBackSubstitutionTest, Accuracy) {
    generate_input(M);
    generate_ref_output(M);

    memset(output, 0, M * sizeof(float));
    qhblas_hvx_back_substitution_af(input_mtx1, input_mtx2, output, M);

    for (uint32_t j = 0; j < M; ++j)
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
TEST(HVXBackSubstitutionTest, NotSupported) {
    GTEST_SKIP() << "HVX float is not supported for this architecture.";
}
#endif
#else
int main() { return 0; }
#endif
