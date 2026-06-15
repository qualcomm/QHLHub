#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration (patched) for test_matrix_inverse_af.c:
 * ------------------------------------------------------------
 * This version migrates the original C accuracy test for
 *   qhblas_matrix_inverse_af
 * preserving the same coverage:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (random invertible matrices)
 *   - Typical flow (multiple random iterations)
 *   - Boundary checks (singular matrix of all ones)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_INPUT   -> InitRandomMatrix() helper
 *   - MATRIX_MULTIPLY       -> MultiplyMatrices() helper
 *   - VALIDATE_MATRIX_INVERSE_F -> ValidateInverseProduct() helper
 *   - Loops over iterations -> Parameterized loop inside test case
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include "qhmath.h"
#include "qhblas.h"
#include "qhblas_test.h"

//static const int32_t MATRIX_N = 3;
//static const float TOL = 0.0001f;

/* Range definitions used by the original test */
struct RangeF { float lo; float hi; };
static const RangeF ranges0[] = {
    { -1000.0f, -100.0f },
    { -100.0f,  -1.0f   },
    { -1.0f,     1.0f   },
    {  1.0f,   100.0f   },
    { 100.0f, 1000.0f   }
};

/* Helper: fill a matrix with random values drawn from the defined ranges */
static void InitRandomMatrix(float* mat, int32_t n) {
    const size_t total = static_cast<size_t>(n * n);
    const size_t seg_cnt = sizeof(ranges0) / sizeof(ranges0[0]);
    const size_t seg_len = (total / seg_cnt) ? (total / seg_cnt) : 1;

    for (size_t i = 0; i < total; ++i) {
        size_t seg = std::min(i / seg_len, seg_cnt - 1);
        float lo = ranges0[seg].lo;
        float hi = ranges0[seg].hi;
        float rnd = lo + (hi - lo) *
                    (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
        mat[i] = rnd;
    }
}

/* Helper: C = A * B (square matrices) */
static void MultiplyMatrices(const float* A, const float* B, float* C, int32_t n) {
    for (int32_t i = 0; i < n; ++i) {
        for (int32_t j = 0; j < n; ++j) {
            float sum = 0.0f;
            for (int32_t k = 0; k < n; ++k) {
                sum += A[i * n + k] * B[k * n + j];
            }
            C[i * n + j] = sum;
        }
    }
}

/* Helper: verify that product ≈ identity within tolerance */
static bool ValidateInverseProduct(const float* prod, int32_t n, float tol) {
    for (int32_t i = 0; i < n; ++i) {
        for (int32_t j = 0; j < n; ++j) {
            float expected = (i == j) ? 1.0f : 0.0f;
            if (std::fabs(prod[i * n + j] - expected) > tol) {
                return false;
            }
        }
    }
    return true;
}

/* Test fixture */
class MatrixInverseAfTest : public ::testing::Test {
protected:
    float input_data[MATRIX_N * MATRIX_N];
    float output_data[MATRIX_N * MATRIX_N];
    float check_data[MATRIX_N * MATRIX_N];

    void SetUp() override {
        std::srand(12345);  // deterministic seed for reproducibility
    }
};

/* Invalid input tests */
TEST_F(MatrixInverseAfTest, InvalidInputs) {
    // Null input pointer
    EXPECT_EQ(qhblas_matrix_inverse_af(nullptr, output_data, MATRIX_N), -1);
    // Null output pointer
    EXPECT_EQ(qhblas_matrix_inverse_af(input_data, nullptr, MATRIX_N), -1);
    // Zero size
    EXPECT_EQ(qhblas_matrix_inverse_af(input_data, output_data, 0), -1);
    // Both null and zero size
    EXPECT_EQ(qhblas_matrix_inverse_af(nullptr, nullptr, 0), -1);
}

/* Randomized invertible matrices */
TEST_F(MatrixInverseAfTest, RandomInverses) {
    const int iterations = 100;  // matches NUMBER_OF_MATRIX_ITERATIONS in original
    int total_errors = 0;
    int singular_count = 0;

    for (int w = 0; w < iterations; ++w) {
        InitRandomMatrix(input_data, MATRIX_N);
        int flag = qhblas_matrix_inverse_af(input_data, output_data, MATRIX_N);
        if (flag == 0) {
            MultiplyMatrices(input_data, output_data, check_data, MATRIX_N);
            bool ok = ValidateInverseProduct(check_data, MATRIX_N, TOL);
            if (!ok) ++total_errors;
        } else {
            ++singular_count;  // matrix happened to be singular
        }
    }

    // At least one successful inversion should have occurred in 100 random tries
    EXPECT_GT(iterations - singular_count, 0);
    EXPECT_EQ(total_errors, 0);
}

/* Explicit singular matrix test (all ones) */
TEST_F(MatrixInverseAfTest, SingularMatrix) {
    // Fill matrix with ones – this matrix is singular (determinant = 0)
    for (size_t i = 0; i < sizeof(input_data) / sizeof(input_data[0]); ++i) {
        input_data[i] = 1.0f;
    }
    int ret = qhblas_matrix_inverse_af(input_data, output_data, MATRIX_N);
    EXPECT_EQ(ret, -1);  // Expect failure / singular indicator
}

/* Note: If linking against gtest_main, remove the following main() */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
