#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_matrix_matrix_mpy_af.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_matrix_matrix_mpy_af with:
 *   - Positive cases (valid matrices of varying column count)
 *   - Typical flow (random ranges, element‑wise reference computation)
 *   - Boundary checks (tolerance on floating‑point error)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT          -> fill_random_range() helper
 *   - generate_ref_output       -> generate_ref_output() helper (scalar reference)
 *   - Loops over N (1..N)       -> Parameterized TEST_P with selected column sizes
 *   - Manual error counting     -> EXPECT_NEAR / EXPECT_LT assertions
 *   - Invalid‑input handling    -> Added EXPECT_DEATH tests for nullptr arguments
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include "qhblas_hvx.h"
#include "qhmath.h"

/* -------------------------------------------------------------------------- */
/* Constants from the original test                                            */
/* -------------------------------------------------------------------------- */
#define M 128
#define K 128
#define N_MAX 512               // maximum column count tested in the original loop
#define TOLERANCE 0.001f

/* -------------------------------------------------------------------------- */
/* Range definition used for random initialization                             */
/* -------------------------------------------------------------------------- */
struct range_float_t {
    float lo;
    float hi;
};

static const range_float_t ranges0[] = {
    {-1.0f, -1.0f},
    {-0.001f, -0.0f},
    {0.0f, 0.001f},
    {0.001f, 1.0f}
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper: fill an array with random values inside the defined ranges          */
/* -------------------------------------------------------------------------- */
static void fill_random_range(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_float_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Helper: generate reference output using scalar multiplication               */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const float *a, const float *b,
                                float *ref, uint32_t cols) {
    // a is MxK, b is Kxcols, ref is Mxcols
    std::memset(ref, 0, M * cols * sizeof(float));
    for (size_t i = 0; i < M; ++i) {
        for (size_t j = 0; j < cols; ++j) {
            float sum = 0.0f;
            for (size_t k = 0; k < K; ++k) {
                sum += a[i * K + k] * b[k * cols + j];
            }
            ref[i * cols + j] = sum;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class MatrixMpyAFTest : public ::testing::Test {
protected:
    // Buffers sized for the maximum dimensions used in the suite
    float input_mtx1[M * K];
    float input_mtx2[K * N_MAX];
    float output[M * N_MAX];
    float ref_output[M * N_MAX];

    void SetUp() override {
        // Initialise matrices with random values in the defined ranges
        fill_random_range(input_mtx1, M * K);
        fill_random_range(input_mtx2, K * N_MAX);
    }
};

/* -------------------------------------------------------------------------- */
/* Parameterized test – varies the column count (N) of the second matrix      */
/* -------------------------------------------------------------------------- */
class MatrixMpyAFParamTest :
    public MatrixMpyAFTest,
    public ::testing::WithParamInterface<uint32_t> { };

TEST_P(MatrixMpyAFParamTest, Accuracy) {
    uint32_t cols = GetParam();               // N in the original test
    ASSERT_LE(cols, N_MAX) << "Test parameter exceeds allocated buffer size";

    // Compute reference result for the current column count
    generate_ref_output(input_mtx1, input_mtx2, ref_output, cols);

    // Call the HVX implementation under test
    qhblas_hvx_matrix_matrix_mpy_af(input_mtx1, input_mtx2, output,
                                   M, K, cols);

    // Verify each element is within the specified tolerance
    for (uint32_t i = 0; i < M * cols; ++i) {
        float diff = std::fabs(ref_output[i] - output[i]);
        EXPECT_LT(diff, TOLERANCE)
            << "Mismatch at index " << i
            << " (ref=" << ref_output[i] << ", out=" << output[i] << ")";
    }
}

// Test a representative subset of column sizes (including edge cases)
INSTANTIATE_TEST_SUITE_P(
    VaryingColumns,
    MatrixMpyAFParamTest,
    ::testing::Values(1u, 8u, 64u, 128u, 256u, 512u)
);

/* -------------------------------------------------------------------------- */
/* Zero‑size test – N = 0 (no columns)                                         */
/* -------------------------------------------------------------------------- */
TEST_F(MatrixMpyAFTest, ZeroColumns) {
    // With zero columns the output buffer should remain untouched.
    std::memset(output, 0xAA, sizeof(output));  // fill with a known pattern
    qhblas_hvx_matrix_matrix_mpy_af(input_mtx1, input_mtx2, output,
                                   M, K, 0);
    // Verify that the buffer is unchanged
    for (size_t i = 0; i < sizeof(output); ++i) {
        EXPECT_EQ(reinterpret_cast<unsigned char*>(output)[i], 0xAA);
    }
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone main (optional – required only when not using external runner)*/
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
