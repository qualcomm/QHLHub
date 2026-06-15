#if RUN_ON_HVX == 1
int main() { return 0; }
#else
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <complex.h>          // C99 complex types

#ifdef __cplusplus
extern "C" {
#endif
#include "qhmath.h"
#include "qhblas.h"
#include "qhblas_internal.h"
#include "qhblas_test.h"
#ifdef __cplusplus
}
#endif

static const size_t MATRIX_SIZE = MATRIX_N * MATRIX_N;
//static const float TOL = 1e-5f;

/* Range definitions used for random matrix generation */
struct RangeF { float lo; float hi; };
static const RangeF ranges0[] = {
    { -1000.0f, -100.0f },
    { -100.0f,  -1.0f  },
    { -1.0f,     1.0f  },
    {  1.0f,   100.0f },
    { 100.0f, 1000.0f }
};

/* Helpers to extract real/imag parts from C99 complex in C++ mode */
static inline float cf_real(float _Complex z) { return __real__ z; }
static inline float cf_imag(float _Complex z) { return __imag__ z; }

static void InitRandomMatrix(float complex *mat) {
    const size_t seg_cnt = sizeof(ranges0) / sizeof(ranges0[0]);
    const size_t seg_len = (MATRIX_SIZE / seg_cnt) ? (MATRIX_SIZE / seg_cnt) : 1;
    for (size_t i = 0; i < MATRIX_SIZE; ++i) {
        size_t seg = std::min(i / seg_len, seg_cnt - 1);
        float lo = ranges0[seg].lo;
        float hi = ranges0[seg].hi;
        float r = lo + (hi - lo) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
        float im = lo + (hi - lo) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
        mat[i] = r + im * I;
    }
}

/* Multiply two 3x3 matrices: C = A * B */
static void MultiplyMatrix(const float complex *A,
                           const float complex *B,
                           float complex *C)
{
    for (size_t r = 0; r < MATRIX_N; ++r) {
        for (size_t c = 0; c < MATRIX_N; ++c) {
            float _Complex sum = 0.0f + 0.0f * I;
            for (size_t k = 0; k < MATRIX_N; ++k) {
                sum += A[r * MATRIX_N + k] * B[k * MATRIX_N + c];
            }
            C[r * MATRIX_N + c] = sum;
        }
    }
}

/* Validate that matrix approximates the identity matrix within tolerance 
static void ValidateInverse(const float _Complex* MATRIX, int32_t N, float tol) {
    for (int32_t i = 0; i < N; i++) {
        for (int32_t j = 0; j < N; j++) {
            float expected = (i == j) ? 1.0f : 0.0f;
            float real_val = cf_real(MATRIX[i * N + j]);
            float imag_val = cf_imag(MATRIX[i * N + j]);

            EXPECT_NEAR(real_val, expected, tol)
                << "Element (" << i << "," << j << ") real part deviates";
            EXPECT_NEAR(imag_val, 0.0f, tol)
                << "Element (" << i << "," << j << ") imag part deviates";
        }
    }
}*/

static void ValidateIdentity(const float _Complex* M, float tol) {
    // Expected identity: [1 0; 0 1]
    EXPECT_NEAR(cf_real(M[0]), 1.0f, tol);
	EXPECT_NEAR(cf_imag(M[0]), 0.0f, tol);
    EXPECT_NEAR(cf_real(M[1]), 0.0f, tol);
    EXPECT_NEAR(cf_imag(M[1]), 0.0f, tol);
    EXPECT_NEAR(cf_real(M[2]), 0.0f, tol);
    EXPECT_NEAR(cf_imag(M[2]), 0.0f, tol);
    EXPECT_NEAR(cf_real(M[3]), 0.0f, tol);
    EXPECT_NEAR(cf_imag(M[3]), 0.0f, tol);
	EXPECT_NEAR(cf_real(M[4]), 1.0f, tol);
    EXPECT_NEAR(cf_imag(M[4]), 0.0f, tol);
	EXPECT_NEAR(cf_real(M[5]), 0.0f, tol);
    EXPECT_NEAR(cf_imag(M[5]),  0.0f, tol);
	EXPECT_NEAR(cf_real(M[6]), 0.0f, tol);
    EXPECT_NEAR(cf_imag(M[6]), 0.0f, tol);
	EXPECT_NEAR(cf_real(M[7]), 0.0f, tol);
    EXPECT_NEAR(cf_imag(M[7]), 0.0f, tol);
	EXPECT_NEAR(cf_real(M[8]), 1.0f, tol);
    EXPECT_NEAR(cf_imag(M[8]), 0.0f, tol);
}

/* Test fixture holding matrices used by all tests */
class MatrixInverse3x3AcfTest : public ::testing::Test {
protected:
    float _Complex input_data[MATRIX_SIZE];
    float _Complex output_data[MATRIX_SIZE];
    float _Complex check_data[MATRIX_SIZE];

    void SetUp() override {
        std::srand(12345);   // deterministic seed for reproducibility
    }
};

/* Accuracy test over a number of random matrices */
TEST_F(MatrixInverse3x3AcfTest, RandomMatricesAccuracy) {
    const int32_t iterations = NUMBER_OF_MATRIX_ITERATIONS > 0 ?
                               NUMBER_OF_MATRIX_ITERATIONS : 100;
    int32_t singular_count = 0;

    for (int32_t w = 0; w < iterations; ++w) {
        InitRandomMatrix(input_data);

        int32_t ret = __qhblas_matrix_inverse3x3_acf(input_data, output_data);
        if (ret == 0) {
            MultiplyMatrix(input_data, output_data, check_data);
            ValidateIdentity(check_data, TOL);
        } else {
            ++singular_count;
        }
    }

    EXPECT_GT(iterations, singular_count) << "All generated matrices were singular";
}

/* Explicit singular matrix test (all ones) */
TEST_F(MatrixInverse3x3AcfTest, SingularMatrixDetection) {
    for (size_t i = 0; i < MATRIX_SIZE; ++i) {
        input_data[i] = 1.0f + 0.0f * I;
    }
    int32_t ret = __qhblas_matrix_inverse3x3_acf(input_data, output_data);
    EXPECT_EQ(ret, -1) << "Singular matrix should return -1";
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
