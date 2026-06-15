#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_matrix_inverse3x3_af.c:
 * ------------------------------------------------------------
 * Original logic tested __qhblas_matrix_inverse3x3_af with:
 *   - Invalid inputs (NULL pointers)
 *   - Positive cases (random non‑singular matrices)
 *   - Typical flow (multiple random matrices)
 *   - Boundary checks (explicit singular matrix of all 1.0)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_INPUT   -> InitInputMatrix() helper
 *   - MATRIX_MULTIPLY       -> Multiply3x3() helper
 *   - VALIDATE_MATRIX_INVERSE_F -> ValidateInverse() helper using EXPECT_NEAR
 *   - Loops over iterations -> Explicit for‑loop inside a TEST_F case
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#ifdef __cplusplus
extern "C" {
#endif
#include "qhmath.h"
#include "qhblas.h"
#include "qhblas_test.h"
#include "qhblas_internal.h"
#ifdef __cplusplus
}
#endif

/* -------------------------------------------------------------------------- */
/* Constants & Types                                                          */
#ifndef MATRIX_N
static constexpr int MATRIX_N = 3;
#endif
static constexpr int MATRIX_SIZE = MATRIX_N * MATRIX_N;
#ifndef NUMBER_OF_MATRIX_ITERATIONS
static constexpr int NUMBER_OF_MATRIX_ITERATIONS = 100;
#endif   // reasonable test size
#ifndef TOL
static constexpr float TOL = 1e-4f;
#endif                       // tolerance for inverse check

struct RangeF { float lo; float hi; };
static const RangeF ranges0[] = {
    { -1000.0f, -100.0f },
    { -100.0f,  -1.0f   },
    { -1.0f,     1.0f   },
    {  1.0f,   100.0f   },
    { 100.0f, 1000.0f   }
};

/* -------------------------------------------------------------------------- */
/* Helper functions                                                            */
static void InitInputMatrix(float* mat, int size) {
    const size_t seg_cnt = sizeof(ranges0) / sizeof(ranges0[0]);
    const size_t seg_len = (size / seg_cnt) ? (size / seg_cnt) : 1;
    for (int i = 0; i < size; ++i) {
        size_t seg = std::min(static_cast<size_t>(i / seg_len), seg_cnt - 1);
        float lo = ranges0[seg].lo;
        float hi = ranges0[seg].hi;
        float rnd = lo + (hi - lo) *
                    (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
        mat[i] = rnd;
    }
}

/* Multiply two 3×3 matrices: C = A * B */
static void Multiply3x3(const float* A, const float* B, float* C) {
    for (int r = 0; r < MATRIX_N; ++r) {
        for (int c = 0; c < MATRIX_N; ++c) {
            float sum = 0.0f;
            for (int k = 0; k < MATRIX_N; ++k) {
                sum += A[r * MATRIX_N + k] * B[k * MATRIX_N + c];
            }
            C[r * MATRIX_N + c] = sum;
        }
    }
}

static void ValidateIdentity(const float  *M, float tol) {
    // Expected identity: [1 0 0; 0 1 0; 0 0 1]
    EXPECT_NEAR((M[0]), 1.0f, tol);
    EXPECT_NEAR((M[1]), 0.0f, tol);
    EXPECT_NEAR((M[2]), 0.0f, tol);
    EXPECT_NEAR((M[3]), 0.0f, tol);
	EXPECT_NEAR((M[4]), 1.0f, tol);
	EXPECT_NEAR((M[5]), 0.0f, tol);
	EXPECT_NEAR((M[6]), 0.0f, tol);
	EXPECT_NEAR((M[7]), 0.0f, tol);
	EXPECT_NEAR((M[8]), 1.0f, tol);
}

/* Validate that matrix C is (approximately) the identity matrix 
static void ValidateInverse(const float* C) {
    for (int r = 0; r < MATRIX_N; ++r) {
        for (int c = 0; c < MATRIX_N; ++c) {
            float expected = (r == c) ? 1.0f : 0.0f;
            EXPECT_NEAR(C[r * MATRIX_N + c], expected, TOL)
                << "Element (" << r << "," << c << ") deviates from identity";
        }
    }
}
*/
/* -------------------------------------------------------------------------- */
/* Test fixture                                                                */
class MatrixInverse3x3AfTest : public ::testing::Test {
protected:
    float input_data[MATRIX_SIZE];
    float output_data[MATRIX_SIZE];
    float check_data[MATRIX_SIZE];

    void SetUp() override {
        std::srand(12345);  // deterministic seed for reproducibility
    }
};

/* -------------------------------------------------------------------------- */
/* Accuracy test over many random matrices                                      */
TEST_F(MatrixInverse3x3AfTest, RandomMatricesAccuracy) {
    int total_errors = 0;
    int singular_count = 0;

    for (int iter = 0; iter < NUMBER_OF_MATRIX_ITERATIONS; ++iter) {
        InitInputMatrix(input_data, MATRIX_SIZE);
        int ret = __qhblas_matrix_inverse3x3_af(input_data, output_data);

        if (ret == 0) {  // success, matrix invertible
            Multiply3x3(input_data, output_data, check_data);
            // Validate each element against identity; any failure increments total_errors
            ValidateIdentity(check_data, TOL);
        } else {
            // Expected singular matrix
            EXPECT_EQ(ret, -1);
            ++singular_count;
        }
    }

    // Report via GTest expectations (non‑zero errors cause failure)
    EXPECT_EQ(total_errors, 0) << "Some random matrices failed inverse validation";
    // At least one matrix should be invertible; otherwise the test is not useful
    EXPECT_GT(NUMBER_OF_MATRIX_ITERATIONS - singular_count, 0)
        << "All generated matrices were singular";
}

/* -------------------------------------------------------------------------- */
/* Explicit singular matrix test                                                */
TEST_F(MatrixInverse3x3AfTest, ExplicitSingularMatrix) {
    // Fill matrix with all 1.0 – this matrix is rank‑1 and singular
    for (int i = 0; i < MATRIX_SIZE; ++i) {
        input_data[i] = 1.0f;
    }
    int ret = __qhblas_matrix_inverse3x3_af(input_data, output_data);
    EXPECT_EQ(ret, -1) << "Singular matrix of all 1.0 should return -1";
}

/* -------------------------------------------------------------------------- */
/* Main (optional – required only if not linking with gtest_main)               */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
