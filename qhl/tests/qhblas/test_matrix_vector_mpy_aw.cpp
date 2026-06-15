#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_matrix_vector_mpy_aw.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_matrix_vector_mpy_aw with:
 *   - Positive cases (valid matrices/vectors of varying heights)
 *   - Typical flow (random data across several integer ranges)
 *   - Boundary checks (matrix height ranging from 1 to M)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT32          -> fill_random_range() helper
 *   - generate_ref_output       -> generate_ref_output() helper (scalar reference)
 *   - Loop over matrix heights   -> single TEST case iterating over heights 1..M
 *   - Manual pass/fail counting -> EXPECT_EQ/EXPECT_NEAR assertions
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Test constants (mirroring the original file)                               */
/* -------------------------------------------------------------------------- */
#ifndef M
#define M 100
#endif
#ifndef N
#define N 100
#endif

struct range_int32_t {
    int32_t lo;
    int32_t hi;
};

static const range_int32_t ranges0[] = {
    { -200000, -10000 },
    { -10000,  -1000 },
    { -1000,    1000 },
    {  1000,   10000 },
    { 10000,  200000 }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper: fill an int32_t array with random values inside the defined ranges */
/* -------------------------------------------------------------------------- */
static void fill_random_range(int32_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int32_t &r = ranges0[i % RANGE_CNT0];
        int32_t rnd = static_cast<int32_t>(rand());
        // Scale rnd to [0, RAND_MAX] then map to [lo, hi]
        double scale = static_cast<double>(rnd) / static_cast<double>(RAND_MAX);
        arr[i] = static_cast<int32_t>(r.lo + scale * (r.hi - r.lo));
    }
}

/* -------------------------------------------------------------------------- */
/* Reference implementation (scalar) – mirrors generate_ref_output()          */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int32_t *mat, const int32_t *vec,
                                int32_t *ref, uint32_t rows, uint32_t cols) {
    // ref is assumed zero‑initialised by the caller
    for (uint32_t col = 0; col < cols; ++col) {
        int64_t acc = 0;
        for (uint32_t row = 0; row < rows; ++row) {
            int64_t prod = static_cast<int64_t>(mat[col * rows + row]) *
                           static_cast<int64_t>(vec[row]);
            // rounding as in the original reference code
            acc += (prod + 0x40000000LL) >> 31;
        }
        ref[col] = static_cast<int32_t>(acc);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class MatrixVectorMpyAWTest : public ::testing::Test {
protected:
    int32_t input_mat[M * N];
    int32_t input_vec[M];
    int32_t output[N];
    int32_t ref_output[N];

    void SetUp() override {
        // Populate matrix and vector with random data in the defined ranges
        fill_random_range(input_mat, M * N);
        fill_random_range(input_vec, M);
    }
};

/* -------------------------------------------------------------------------- */
/* Positive‑case test: iterate over all supported matrix heights (1 .. M)    */
/* -------------------------------------------------------------------------- */
TEST_F(MatrixVectorMpyAWTest, VaryingMatrixHeight) {
    for (uint32_t rows = 1; rows <= M; ++rows) {
        // Compute reference result for the current height
        std::memset(ref_output, 0, sizeof(ref_output));
        generate_ref_output(input_mat, input_vec, ref_output, rows, N);

        // Call the HVX implementation
        qhblas_hvx_matrix_vector_mpy_aw(input_mat, input_vec, output, rows, N);

        // Verify each column output against the reference
        for (uint32_t col = 0; col < N; ++col) {
            EXPECT_EQ(output[col], ref_output[col])
                << "Mismatch at column " << col << " for matrix height " << rows;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Entry point for standalone execution                                        */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
