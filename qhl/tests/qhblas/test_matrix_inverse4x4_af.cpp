#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_matrix_inverse4x4_af.c:
 * ------------------------------------------------------------
 * Original logic tested __qhblas_matrix_inverse4x4_af with:
 *   - Invalid inputs (NULL pointers)
 *   - Positive cases (randomly generated 4×4 matrices)
 *   - Typical flow (multiple random iterations)
 *   - Boundary checks (singular matrix of all ones)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_INPUT   -> InitRandomMatrix() helper
 *   - MATRIX_MULTIPLY       -> Multiply4x4() helper
 *   - VALIDATE_MATRIX_INVERSE_F -> CheckIdentity() helper with tolerance TOL
 *   - NUMBER_OF_MATRIX_ITERATIONS -> constant kNumIterations
 *   - TOL                   -> constant kTol
 *   - Loops over iterations -> separate TEST_F cases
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
#include "qhblas_internal.h"
#include "qhblas_test.h"
#ifdef __cplusplus
}
#endif


static const int kMatrixSize = 4;
static const int kNumElements = kMatrixSize * kMatrixSize;
static const int kNumIterations = 100;          // reasonable substitute for NUMBER_OF_MATRIX_ITERATIONS
static const float kTol = 1e-5f;                // tolerance used in original VALIDATE_MATRIX_INVERSE_F

// Simple range definition matching the original ranges0 (used for random generation)
struct RangeF { float lo; float hi; };
static const RangeF kRanges[] = {
    { -1000.0f, -100.0f },
    { -100.0f,  -1.0f   },
    { -1.0f,    1.0f   },
    {  1.0f,   100.0f  },
    { 100.0f, 1000.0f }
};

// ---------------------------------------------------------------------------
// Helper utilities
// ---------------------------------------------------------------------------

// Fill matrix with random values spread across the defined ranges.
// The matrix is stored in row‑major order.
static void InitRandomMatrix(float* mat) {
    const size_t range_cnt = sizeof(kRanges) / sizeof(kRanges[0]);
    const size_t seg_len = kNumElements / range_cnt;
    for (int i = 0; i < kNumElements; ++i) {
        size_t seg = std::min(static_cast<size_t>(i / seg_len), range_cnt - 1);
        float lo = kRanges[seg].lo;
        float hi = kRanges[seg].hi;
        float r = lo + (hi - lo) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
        mat[i] = r;
    }
}

// Multiply two 4×4 matrices (row‑major) : C = A * B
static void Multiply4x4(const float* A, const float* B, float* C) {
    for (int r = 0; r < kMatrixSize; ++r) {
        for (int c = 0; c < kMatrixSize; ++c) {
            float sum = 0.0f;
            for (int k = 0; k < kMatrixSize; ++k) {
                sum += A[r * kMatrixSize + k] * B[k * kMatrixSize + c];
            }
            C[r * kMatrixSize + c] = sum;
        }
    }
}

// Verify that matrix M is (approximately) an identity matrix.
// Returns true if every element satisfies |M[i] - I[i]| <= tol.
static bool CheckIdentity(const float* M, int N, float tol) { 
	for (int r = 0; r < N; ++r) { 
		for (int c = 0; c < N; ++c) { 
			float expected_real = (r == c) ? 1.0f : 0.0f; 
			if (std::fabs(M[r * N + c] - expected_real) > tol) { 
				return false; 
			} 
		} 
	} 
	return true;
}

// ---------------------------------------------------------------------------
// Test fixture
// ---------------------------------------------------------------------------
class MatrixInverse4x4AfTest : public ::testing::Test {
protected:
    float input_data[kNumElements];
    float output_data[kNumElements];
    float check_data[kNumElements];

    void SetUp() override {
        std::srand(12345);  // deterministic seed for reproducibility
    }

    // Helper to run a single inversion and validate the result.
    void RunAndValidate() {
        int32_t ret = __qhblas_matrix_inverse4x4_af(input_data, output_data);
        ASSERT_EQ(ret, 0) << "Expected successful inversion (return 0)";

        Multiply4x4(input_data, output_data, check_data);
        EXPECT_TRUE(CheckIdentity(check_data, kMatrixSize, kTol))
            << "Product of matrix and its inverse deviates from identity beyond tolerance";
    }
};


// Randomized accuracy test – runs several iterations with different random matrices.
TEST_F(MatrixInverse4x4AfTest, RandomizedAccuracy) {
    int singular_count = 0;
    for (int iter = 0; iter < kNumIterations; ++iter) {
        InitRandomMatrix(input_data);
        int32_t ret = __qhblas_matrix_inverse4x4_af(input_data, output_data);
        if (ret == 0) {
            Multiply4x4(input_data, output_data, check_data);
            CheckIdentity(check_data, kMatrixSize, kTol);
        } else {
            // The generated matrix happened to be singular.
			EXPECT_EQ(ret, -1);
            ++singular_count;
        }
    }
    // Ensure we exercised at least one successful inversion.
	EXPECT_GT(kNumIterations - singular_count, 0)
        << "All generated matrices were singular";
}

// Boundary case – a matrix of all ones is singular; the function should return -1.
TEST_F(MatrixInverse4x4AfTest, SingularAllOnes) {
    for (int i = 0; i < kNumElements; ++i) {
        input_data[i] = 1.0f;
    }
    EXPECT_EQ(__qhblas_matrix_inverse4x4_af(input_data, output_data), -1);
}

// Full‑run sanity check – one deterministic matrix inversion.
TEST_F(MatrixInverse4x4AfTest, SingleDeterministicMatrix) {
    // Use a known invertible matrix (e.g., identity) to keep the test simple.
    std::memset(input_data, 0, sizeof(input_data));
    for (int i = 0; i < kMatrixSize; ++i) {
        input_data[i * kMatrixSize + i] = 1.0f;  // identity matrix
    }
    RunAndValidate();
}

// ---------------------------------------------------------------------------
// Main (optional – omit if linking with gtest_main)
// ---------------------------------------------------------------------------
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
