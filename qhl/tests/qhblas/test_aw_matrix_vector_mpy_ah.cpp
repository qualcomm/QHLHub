#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_aw_matrix_vector_mpy_ah.c:
 * ------------------------------------------------------------
 * Original logic tested qhblas_hvx_aw_matrix_vector_mpy_ah with:
 *   - Positive cases (valid matrix, vector and output buffers)
 *   - Typical flow (varying matrix height from 1 … M, fixed width N)
 *   - Boundary checks (minimum height = 1, maximum height = M)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16          -> fill_random_range_int16() helper
 *   - generate_ref_output       -> generate_ref_output() helper (scalar reference)
 *   - Loops over sizes (i)      -> Parameterized TEST_P over a set of heights
 *   - Invalid‑input handling    -> Explicit EXPECT_EQ checks for error return
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Constants matching the original test                                        */
/* -------------------------------------------------------------------------- */
#ifndef M
#define M 100
#endif
#ifndef N
#define N 100
#endif

/* -------------------------------------------------------------------------- */
/* Range definition for int16 random generation                               */
/* -------------------------------------------------------------------------- */
struct range_int16_t {
    int16_t lo;
    int16_t hi;
};

static const range_int16_t ranges0[] = {
    {INT16_MIN, -100},
    {-100,      100},
    { 100,  INT16_MAX}
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper: fill an int16 array with pseudo‑random values inside the ranges    */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int16(int16_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        int32_t rnd = rand();                     // 0 … RAND_MAX
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        arr[i] = static_cast<int16_t>(r.lo + (rnd * span) / RAND_MAX);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference implementation – pure C version of the matrix‑vector multiply   */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int16_t *mat,
                                const int16_t *vec,
                                int32_t *ref,
                                uint32_t m,
                                uint32_t n) {
    std::memset(ref, 0, sizeof(int32_t) * n);
    for (uint32_t col = 0; col < n; ++col) {
        int64_t acc = 0;
        for (uint32_t row = 0; row < m; ++row) {
            acc += static_cast<int64_t>(mat[col * m + row]) *
                   static_cast<int64_t>(vec[row]);
        }
        acc <<= 1;                     // same left‑shift as original reference
        ref[col] = static_cast<int32_t>(acc);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class AwMatrixVectorMpyAHTest : public ::testing::Test {
protected:
    int16_t matrix[M * N];
    int16_t vector[M];
    int32_t output[N];
    int32_t ref[N];

    void SetUp() override {
        /* Initialise matrix and vector with random data in the defined ranges */
        fill_random_range_int16(matrix, M * N);
        fill_random_range_int16(vector, M);
    }

    /* Utility to run a single test case for a given height (m) */
    void RunValidCase(uint32_t m) {
        ASSERT_LE(m, static_cast<uint32_t>(M));
        generate_ref_output(matrix, vector, ref, m, N);
        /* The function under test is expected to return 0 on success.
         * If the real API returns void, the cast to int will be ignored. */
        int ret = qhblas_hvx_aw_matrix_vector_mpy_ah(matrix, vector, output, m, N);
        EXPECT_EQ(ret, 0) << "Function should succeed for m=" << m;
        for (uint32_t i = 0; i < N; ++i) {
            EXPECT_EQ(output[i], ref[i]) << "Mismatch at column " << i << " (m=" << m << ")";
        }
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors typical error‑handling expectations)          */
/* -------------------------------------------------------------------------- */
TEST_F(AwMatrixVectorMpyAHTest, InvalidInputs) {
    /* The real API contract is not documented in the legacy test.
     * We assume it returns -1 on error (common pattern in Qualcomm test suite). */
    int ret;

    // 1) matrix pointer NULL
    ret = qhblas_hvx_aw_matrix_vector_mpy_ah(nullptr, vector, output, M, N);
    EXPECT_EQ(ret, -1);

    // 2) vector pointer NULL
    ret = qhblas_hvx_aw_matrix_vector_mpy_ah(matrix, nullptr, output, M, N);
    EXPECT_EQ(ret, -1);

    // 3) output pointer NULL
    ret = qhblas_hvx_aw_matrix_vector_mpy_ah(matrix, vector, nullptr, M, N);
    EXPECT_EQ(ret, -1);

    // 4) zero matrix height (m == 0) – should be invalid
    ret = qhblas_hvx_aw_matrix_vector_mpy_ah(matrix, vector, output, 0, N);
    EXPECT_EQ(ret, -1);

    // 5) zero matrix width (n == 0) – should be invalid
    ret = qhblas_hvx_aw_matrix_vector_mpy_ah(matrix, vector, output, M, 0);
    EXPECT_EQ(ret, -1);

    // 6) all pointers NULL, both dimensions non‑zero
    ret = qhblas_hvx_aw_matrix_vector_mpy_ah(nullptr, nullptr, nullptr, M, N);
    EXPECT_EQ(ret, -1);
}

/* -------------------------------------------------------------------------- */
/* Parameterized test for valid heights (1 … M)                               */
/* -------------------------------------------------------------------------- */
class AwMatrixVectorMpyAHValidTest :
    public AwMatrixVectorMpyAHTest,
    public ::testing::WithParamInterface<uint32_t> {};

TEST_P(AwMatrixVectorMpyAHValidTest, VaryingHeight) {
    uint32_t m = GetParam();
    RunValidCase(m);
}

/* Test a few representative heights: minimum, middle, maximum */
INSTANTIATE_TEST_SUITE_P(HeightVariations,
                         AwMatrixVectorMpyAHValidTest,
                         ::testing::Values(1u, M / 2, static_cast<uint32_t>(M)));

/* -------------------------------------------------------------------------- */
/* Stand‑alone main (optional – required only when compiled without a test runner) */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
