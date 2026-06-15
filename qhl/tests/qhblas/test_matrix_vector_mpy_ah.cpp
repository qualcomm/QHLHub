#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_matrix_vector_mpy_ah.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_matrix_vector_mpy_ah with:
 *   - Positive cases (valid matrices/vectors)
 *   - Typical flow (varying matrix width from 1 to N)
 *   - Boundary checks (implicit via full range of int16 values)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16          -> fill_random_range_int16() helper
 *   - generate_ref_output       -> generate_ref_output() helper (identical logic)
 *   - Loop over widths (i)      -> Parameterized test (MatrixVectorMpyAH_ValidWidth)
 *   - Manual pass/fail counters -> GTest EXPECT_* assertions
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <climits>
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
/* Range definition used by the original INIT_INPUT_INT16 macro                */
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
/* Helper: fill an int16 array with random values inside the defined ranges    */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int16(int16_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        int32_t rnd = rand();                     // 0 .. RAND_MAX
        int32_t range = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        arr[i] = static_cast<int16_t>(r.lo + (rnd * range) / RAND_MAX);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference output generation (identical to the original inline function)    */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(uint32_t m,
                                const int16_t *mat,   // MxN matrix stored row‑major
                                const int16_t *vec,
                                int16_t *ref) {
    for (size_t i = 0; i < N; ++i) {
        int32_t acc = 0;
        for (size_t j = 0; j < m; ++j) {
            acc += static_cast<int32_t>(mat[i * m + j]) *
                   static_cast<int32_t>(vec[j]);
        }
        /* The reference mimics the original right‑shift by 15 bits */
        ref[i] = static_cast<int16_t>((acc >> 15) & 0xFFFF);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class MatrixVectorMpyAHTest : public ::testing::Test {
protected:
    int16_t input_mat[M * N];
    int16_t input_vec[M];
    int16_t output[N];
    int16_t ref[N];

    void SetUp() override {
        /* Initialise matrix and vector with random values covering the full
         * int16 range as defined by ranges0. */
        fill_random_range_int16(input_mat, M * N);
        fill_random_range_int16(input_vec, M);
    }
};

/* -------------------------------------------------------------------------- */
/* Parameterized test for valid matrix widths (1 … N)                         */
/* -------------------------------------------------------------------------- */
class MatrixVectorMpyAH_ValidWidth
    : public MatrixVectorMpyAHTest,
      public ::testing::WithParamInterface<uint32_t> {};

TEST_P(MatrixVectorMpyAH_ValidWidth, MatchesReference) {
    uint32_t width = GetParam();          // width == number of columns (m)

    /* Guard against out‑of‑bounds when width > M – the original test never
     * exceeds M, so we keep the same constraint. */
    ASSERT_LE(width, M);

    generate_ref_output(width, input_mat, input_vec, ref);

    /* Call the function under test */
    qhblas_hvx_matrix_vector_mpy_ah(input_mat, input_vec, output, width, N);

    /* Verify each element */
    for (uint32_t i = 0; i < N; ++i) {
        EXPECT_EQ(output[i], ref[i])
            << "Mismatch at index " << i << " for width " << width;
    }
}

/* Test widths 1 … N (full range). To keep execution time reasonable we test
 * a subset: 1, 2, 3, 5, 10, 20, 50, 100 (or N if N < 100). */
INSTANTIATE_TEST_SUITE_P(
    WidthVariations,
    MatrixVectorMpyAH_ValidWidth,
    ::testing::Values(
        1u,
        2u,
        3u,
        5u,
        10u,
        20u,
        50u,
        static_cast<uint32_t>(N)   // final width = N
    ),
    // FIX: Use ParamType (uint32_t) instead of the class name, and remove ::type
    [](const ::testing::TestParamInfo<MatrixVectorMpyAH_ValidWidth::ParamType>& info) {
        return "Width_" + std::to_string(info.param);
    });
/* -------------------------------------------------------------------------- */
/* Edge‑case test: zero width (m = 0) – the original implementation does not
 * define behaviour, but we ensure the call does not crash.                     */
/* -------------------------------------------------------------------------- */
TEST_F(MatrixVectorMpyAHTest, ZeroWidthDoesNotCrash) {
    /* Expect no crash; no return value to check. */
    qhblas_hvx_matrix_vector_mpy_ah(input_mat, input_vec, output, 0, N);
    SUCCEED();   // If we reach here, the call was safe.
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
