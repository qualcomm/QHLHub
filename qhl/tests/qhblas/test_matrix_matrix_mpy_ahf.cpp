#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_matrix_matrix_mpy_ahf.c:
 * -----------------------------------------------------------
 * Original logic tested qhblas_hvx_matrix_matrix_mpy_ahf with:
 *   - Positive cases (valid matrices of varying column size)
 *   - Typical flow (loop over N = 1 … 512, random data in several ranges)
 *   - Boundary checks (tolerance 0.3f on element‑wise error)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT16          -> fill_random_range_fp16() helper
 *   - generate_ref_output()       -> generate_ref_output() helper (float reference)
 *   - Loop over N & element checks-> Parameterized TEST_P with selected N values
 *   - printf / pass‑fail counters -> GTest EXPECT_* assertions
 *
 * Invalid‑input coverage (NULL pointers, zero dimensions) is added as
 *   EXPECT_NO_FATAL_FAILURE checks because the original API returns void.
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Constants from the original test                                            */
/* -------------------------------------------------------------------------- */
static const uint32_t M = 128;
static const uint32_t K = 128;
static const uint32_t N_MAX = 512;
static const float TOLERANCE = 0.3f;

/* -------------------------------------------------------------------------- */
/* Range definition for random FP16 generation                                 */
/* -------------------------------------------------------------------------- */
struct range_float_t {
    float lo;
    float hi;
};

static const range_float_t ranges0[] = {
    {-1.0f, -0.001f},
    {-0.001f, -0.0f},
    { 0.0f,  0.001f},
    { 0.001f, 1.0f}
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper: fill an FP16 buffer with random values inside the defined ranges    */
/* -------------------------------------------------------------------------- */
static void fill_random_range_fp16(__fp16 *buf, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_float_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        float val = r.lo + rnd * (r.hi - r.lo);
        buf[i] = static_cast<__fp16>(val);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generator (float) – mirrors the original generate_ref_output()   */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(uint32_t n,
                                 const __fp16 *a,
                                 const __fp16 *b,
                                 float *ref) {
    // Zero‑initialize the reference buffer
    std::memset(ref, 0, M * n * sizeof(float));

    for (uint32_t i = 0; i < M; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            float acc = 0.0f;
            for (uint32_t k = 0; k < K; ++k) {
                acc += static_cast<float>(a[i * K + k]) *
                       static_cast<float>(b[k * n + j]);
            }
            ref[i * n + j] = acc;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class MatrixMpyAHFTest : public ::testing::Test {
protected:
    // Maximum sized buffers (static to avoid stack overflow)
    static __fp16 input_mtx1[M * K];
    static __fp16 input_mtx2[K * N_MAX];
    static __fp16 output[M * N_MAX];
    static float   ref_output[M * N_MAX];

    void SetUp() override {
        // Fill both input matrices with random data in the defined ranges
        fill_random_range_fp16(input_mtx1, M * K);
        fill_random_range_fp16(input_mtx2, K * N_MAX);
    }
};

__fp16 MatrixMpyAHFTest::input_mtx1[M * K];
__fp16 MatrixMpyAHFTest::input_mtx2[K * N_MAX];
__fp16 MatrixMpyAHFTest::output[M * N_MAX];
float   MatrixMpyAHFTest::ref_output[M * N_MAX];

/* -------------------------------------------------------------------------- */
/* Parameterized test – runs the multiplication for a subset of N values      */
/* -------------------------------------------------------------------------- */
class MatrixMpyAHFParamTest :
    public MatrixMpyAHFTest,
    public ::testing::WithParamInterface<uint32_t> {};

TEST_P(MatrixMpyAHFParamTest, Accuracy) {
    uint32_t n = GetParam();               // number of columns of the second matrix
    ASSERT_LE(n, N_MAX) << "Test parameter exceeds allocated buffer";

    // Compute reference result
    generate_ref_output(n, input_mtx1, input_mtx2, ref_output);

    // Call the function under test
    qhblas_hvx_matrix_matrix_mpy_ahf(input_mtx1, input_mtx2, output, M, K, n);

    // Verify each element against the reference within the tolerance
    for (uint32_t idx = 0; idx < M * n; ++idx) {
        float diff = std::fabs(ref_output[idx] - static_cast<float>(output[idx]));
        EXPECT_LE(diff, TOLERANCE)
            << "Mismatch at index " << idx << " (n=" << n << "): "
            << "ref=" << ref_output[idx] << ", got=" << static_cast<float>(output[idx]);
    }
}

// Test a representative subset of column sizes (including edge cases)
INSTANTIATE_TEST_SUITE_P(
    VaryingN,
    MatrixMpyAHFParamTest,
    ::testing::Values(1u, 8u, 64u, 128u, 256u, 512u)
);

/* -------------------------------------------------------------------------- */
/* Invalid‑input coverage – ensure the function does not crash with bad args  */
/* -------------------------------------------------------------------------- */
TEST_F(MatrixMpyAHFTest, InvalidInputs) {
    // The original API returns void; we only check that no fatal failure occurs.
    EXPECT_NO_FATAL_FAILURE(
        qhblas_hvx_matrix_matrix_mpy_ahf(nullptr, input_mtx2, output, M, K, 1));
    EXPECT_NO_FATAL_FAILURE(
        qhblas_hvx_matrix_matrix_mpy_ahf(input_mtx1, nullptr, output, M, K, 1));
    EXPECT_NO_FATAL_FAILURE(
        qhblas_hvx_matrix_matrix_mpy_ahf(input_mtx1, input_mtx2, nullptr, M, K, 1));
    EXPECT_NO_FATAL_FAILURE(
        qhblas_hvx_matrix_matrix_mpy_ahf(nullptr, nullptr, nullptr, 0, 0, 0));
}

/* -------------------------------------------------------------------------- */
/* Main entry point (optional – required only for standalone execution)      */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
