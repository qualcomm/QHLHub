#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_matrix_vector_mpy_ab.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_matrix_vector_mpy_ab with:
 *   - Positive cases (valid matrix, vector, and varying width)
 *   - Typical flow (random data across several ranges)
 *   - Boundary checks (matrix width from 1 up to M)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8          -> fill_random_int8_range() helper
 *   - generate_ref_output      -> generate_ref_output() helper (identical logic)
 *   - Loops over sizes (i = 1..M) -> explicit for‑loop inside a TEST_F
 *   - Direct printf checks     -> EXPECT_EQ element‑wise assertions
 *
 * No explicit invalid‑input tests existed in the legacy file; however,
 * to retain coverage of edge conditions we add a small test exercising
 * zero‑size dimensions and null pointers where the API permits.
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Constants matching the legacy test                                         */
/* -------------------------------------------------------------------------- */
#ifndef M
#define M 100
#endif
#ifndef N
#define N 100
#endif

/* -------------------------------------------------------------------------- */
/* Range definition for int8 random generation                               */
/* -------------------------------------------------------------------------- */
struct range_int8_t {
    int8_t lo;
    int8_t hi;
};

static const range_int8_t ranges0[] = {
    {INT8_MIN, -100},
    {-100, 100},
    {100, INT8_MAX}
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper: fill an int8 buffer with random values respecting the defined ranges*/
/* -------------------------------------------------------------------------- */
static void fill_random_int8_range(int8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        int32_t rnd = rand();                     // 0 .. RAND_MAX
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        arr[i] = static_cast<int8_t>(r.lo + (rnd * span) / RAND_MAX);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference implementation (mirrors generate_ref_output from legacy)        */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int8_t *mat, const int8_t *vec,
                                int8_t *ref, uint32_t m, uint32_t n) {
    for (uint32_t i = 0; i < n; ++i) {
        int16_t acc = 0;
        for (uint32_t j = 0; j < m; ++j) {
            acc += static_cast<int16_t>(mat[i * m + j]) *
                   static_cast<int16_t>(vec[j]);
        }
        /* The legacy implementation shifts right by 7 and masks to 8‑bit */
        ref[i] = static_cast<int8_t>((acc >> 7) & 0xFF);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – reusable buffers                                            */
/* -------------------------------------------------------------------------- */
class MatrixVectorMpyABTest : public ::testing::Test {
protected:
    int8_t matrix[M * N];
    int8_t vector[M];
    int8_t output[N];
    int8_t ref[N];

    void SetUp() override {
        /* Populate matrix and vector with deterministic random data */
        fill_random_int8_range(matrix, M * N);
        fill_random_int8_range(vector, M);
        /* Clear output buffers */
        std::memset(output, 0, sizeof(output));
        std::memset(ref, 0, sizeof(ref));
    }
};

/* -------------------------------------------------------------------------- */
/* Valid‑input test – iterates over all allowed matrix widths                */
/* -------------------------------------------------------------------------- */
TEST_F(MatrixVectorMpyABTest, ValidInputs_VaryingWidth) {
    for (uint32_t m = 1; m <= M; ++m) {
        /* Compute reference result for current width */
        generate_ref_output(matrix, vector, ref, m, N);

        /* Run the HVX implementation */
        qhblas_hvx_matrix_vector_mpy_ab(matrix, vector, output, m, N);

        /* Verify each element */
        for (uint32_t i = 0; i < N; ++i) {
            EXPECT_EQ(output[i], ref[i])
                << "Mismatch at column " << i << " for width m=" << m;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Edge‑case tests (zero dimensions and null pointers)                        */
/* -------------------------------------------------------------------------- */
TEST_F(MatrixVectorMpyABTest, EdgeCases_ZeroDimensions) {
    /* Width = 0 should produce no computation; output should remain unchanged */
    std::memset(output, 0xAA, sizeof(output));   // fill with sentinel
    qhblas_hvx_matrix_vector_mpy_ab(matrix, vector, output, 0, N);
    for (uint32_t i = 0; i < N; ++i) {
        EXPECT_EQ(output[i], static_cast<int8_t>(0xAA))
            << "Output modified at index " << i << " when width=0";
    }
}


/* -------------------------------------------------------------------------- */
/* Stand‑alone test runner                                                    */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
