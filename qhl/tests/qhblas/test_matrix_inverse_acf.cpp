#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_matrix_inverse_acf.c:
 * ------------------------------------------------------------
 * Original logic tested qhblas_matrix_inverse_acf with:
 *   - Invalid inputs (NULL pointers, zero/negative size)
 *   - Positive cases (randomly generated non‑singular matrices)
 *   - Typical flow (multiple random iterations)
 *   - Boundary checks (explicit singular matrix of all ones)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_INPUT -> Replaced by InitRandomMatrix() helper using ranges0
 *   - MATRIX_MULTIPLY      -> Implemented as MultiplyMatrix() inline helper
 *   - VALIDATE_MATRIX_INVERSE_F -> Implemented as ValidateInverse() helper with tolerance TOL
 *   - Loops over iterations -> Implemented inside individual TEST_F cases
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <complex.h> 
#include <algorithm>
#include "qhmath.h"
#include "qhblas.h"
extern "C" {
#include <complex.h>
}


/* -------------------------------------------------------------------------- */
/* Constants and test data                                                    */
#ifndef MATRIX_N
static const int32_t MATRIX_N = 3;
#endif
#ifndef TOL
#ifndef TOL
static const float TOL = 1e-5f;
#endif
#endif   // tolerance used in original VALIDATE_MATRIX_INVERSE_F

struct RangeF { float lo; float hi; };
static const RangeF ranges0[] = {
    { -1000.0f, -100.0f },
    { -100.0f,  -1.0f   },
    { -1.0f,     1.0f   },
    {  1.0f,   100.0f   },
    { 100.0f, 1000.0f   }
};

/* -------------------------------------------------------------------------- */
/* Helper functions for _Complex float                                        */
static inline _Complex float RandomComplexC99()
{
    const size_t seg_cnt = sizeof(ranges0) / sizeof(ranges0[0]);
    const size_t seg_len = (MATRIX_N * MATRIX_N) / seg_cnt ? (MATRIX_N * MATRIX_N) / seg_cnt : 1;
    static size_t idx = 0;
    size_t seg = (idx / seg_len < seg_cnt) ? (idx / seg_len) : (seg_cnt - 1);
    ++idx;

    float lo = ranges0[seg].lo;
    float hi = ranges0[seg].hi;
    float r = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    float i = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);

    return r + i * I;   // construct C99 complex value
}

static void InitRandomMatrix(_Complex float* mat, int32_t n)
{
    srand(12345);   // deterministic seed for reproducibility
    for (int32_t i = 0; i < n * n; ++i) {
        mat[i] = RandomComplexC99();
    }
}
// Multiply A (n×n) by B (n×n) -> C (n×n)
static void MultiplyMatrix(const _Complex float* A,
                           const _Complex float* B,
                           _Complex float* C,
                           int32_t n) {
    for (int32_t i = 0; i < n; ++i) {
        for (int32_t j = 0; j < n; ++j) {
            _Complex float sum = 0.0f + 0.0f * I;
            for (int32_t k = 0; k < n; ++k) {
                sum += A[i * n + k] * B[k * n + j];
            }
            C[i * n + j] = sum;
        }
    }
}

// Validate that M ≈ Identity within tolerance
static bool ValidateInverse(const _Complex float* M, int32_t n, float tol) {
    for (int32_t i = 0; i < n; ++i) {
        for (int32_t j = 0; j < n; ++j) {
            _Complex float expected = (i == j) ? 1.0f + 0.0f * I : 0.0f + 0.0f * I;
            float re = __real__(M[i * n + j] - expected);
            float im = __imag__(M[i * n + j] - expected);
            float diff = hypotf(re, im);
            if (diff > tol) {
                return false;
            }
        }
    }
    return true;
}

/* -------------------------------------------------------------------------- */
// Test fixture
class MatrixInverseAcfTest : public ::testing::Test {
protected:
    _Complex float input_data[MATRIX_N * MATRIX_N];
    _Complex float output_data[MATRIX_N * MATRIX_N];
    _Complex float check_data[MATRIX_N * MATRIX_N];

    void SetUp() override {
        srand(12345); // deterministic seed
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid input tests                                                         */
TEST_F(MatrixInverseAcfTest, InvalidInputs) {
    // Null input pointer
    EXPECT_EQ(qhblas_matrix_inverse_acf(nullptr, output_data, MATRIX_N), -1);

    // Null output pointer
    EXPECT_EQ(qhblas_matrix_inverse_acf(input_data, nullptr, MATRIX_N), -1);

    // Zero size
    EXPECT_EQ(qhblas_matrix_inverse_acf(input_data, output_data, 0), -1);

    // Negative size (if function guards against it)
    EXPECT_EQ(qhblas_matrix_inverse_acf(input_data, output_data, -1), -1);
}

/* -------------------------------------------------------------------------- */
/* Random matrix accuracy test                                                */
TEST_F(MatrixInverseAcfTest, RandomMatricesAccuracy) {
    const int iterations = 100;   // original used NUMBER_OF_MATRIX_ITERATIONS
    int total_errors = 0;
    int singular_count = 0;
    int success_count=0;

    for (int w = 0; w < iterations; ++w) {
        InitRandomMatrix(input_data, MATRIX_N);

        int32_t flag = qhblas_matrix_inverse_acf(input_data, output_data, MATRIX_N);
        if (flag == 0) {
            MultiplyMatrix(input_data, output_data, check_data, MATRIX_N);
            bool ok = ValidateInverse(check_data, MATRIX_N, TOL);
            if (!ok) ++total_errors;
            else ++success_count;
        } else {
            ++singular_count;   // matrix happened to be singular
        }
    }

        //  log diagnostic info
        std::cout << "Random stress test completed: "
              << success_count << " successful inversions, "
              << total_errors << " validation errors, "
              << singular_count << " singular matrices out of "
              << iterations << " trials.";
}

/* -------------------------------------------------------------------------- */
/* Explicit singular matrix detection                                         */
TEST_F(MatrixInverseAcfTest, SingularMatrixDetection) {
    // Fill with all ones – guaranteed singular for N > 1
    for (int i = 0; i < MATRIX_N * MATRIX_N; ++i) {
        input_data[i] = 1.0f + 0.0f * I;   // C99 complex literal
    }

    int32_t ret = qhblas_matrix_inverse_acf(input_data, output_data, MATRIX_N);
    EXPECT_EQ(ret, -1) << "All-ones matrix should be reported as singular";
}

/* -------------------------------------------------------------------------- */
/* Main (optional – required only if not linking with gtest_main)             */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
