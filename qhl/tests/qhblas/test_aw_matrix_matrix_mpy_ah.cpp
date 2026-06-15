#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_aw_matrix_matrix_mpy_ah.c:
 * ------------------------------------------------------------
 * Original logic tested qhblas_hvx_aw_matrix_matrix_mpy_ah with:
 *   - Positive cases (valid input matrices of varying column size)
 *   - Typical flow (random data drawn from several int16 ranges)
 *   - Boundary checks (column size ranging from 1 up to N = 512)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16          -> fill_random_int16() helper
 *   - generate_ref_output       -> generate_ref_output() helper (scalar reference)
 *   - printf‑based loops        -> Parameterized TEST_P with EXPECT_EQ checks
 *   - memset of ref_output      -> std::fill to reset reference buffer
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <algorithm>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_int16_t {
    int16_t lo;
    int16_t hi;
};

static const range_int16_t ranges0[] = {
    { -10000, -1000 },
    { -1000,   1000 },
    {  1000,  10000 }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Test dimensions (original constants)                                      */
/* -------------------------------------------------------------------------- */

constexpr uint32_t M = 128;
constexpr uint32_t K = 128;
constexpr uint32_t N_MAX = 512;

/* -------------------------------------------------------------------------- */
/* Buffers used by the tests                                                 */
/* -------------------------------------------------------------------------- */

static int16_t input_mtx1[M * K];
static int16_t input_mtx2[K * N_MAX];
static int32_t output[M * N_MAX];
static int32_t ref_output[M * N_MAX];

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT16)                             */
/* -------------------------------------------------------------------------- */
static void fill_random_int16(int16_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        int32_t rnd = rand();                     // 0 … RAND_MAX
        int32_t range = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        arr[i] = static_cast<int16_t>(r.lo + (rnd * range) / RAND_MAX);
    }
}

/* -------------------------------------------------------------------------- */
/* Saturate a 64‑bit intermediate value to 32‑bit signed range               */
/* -------------------------------------------------------------------------- */
static inline void sat32(int64_t *number) {
    if (*number > INT32_MAX) *number = INT32_MAX;
    if (*number < INT32_MIN) *number = INT32_MIN;
}

/* -------------------------------------------------------------------------- */
/* Reference generation (scalar implementation)                              */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(uint32_t n) {
    // n is the number of columns of the second matrix (i in original code)
    for (uint32_t i = 0; i < M; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            int64_t acc = 0;
            for (uint32_t k = 0; k < K; ++k) {
                int64_t prod = static_cast<int64_t>(input_mtx1[i * K + k]) *
                               static_cast<int64_t>(input_mtx2[k * n + j]);
                prod <<= 1;                     // left shift by 1 as in original
                acc = ref_output[i * n + j] + prod;
                sat32(&acc);
                ref_output[i * n + j] = static_cast<int32_t>(acc);
            }
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – common setup for all tests                                 */
/* -------------------------------------------------------------------------- */
class MatrixMpyAHTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Seed once for reproducibility; can be changed if needed
        srand(0x1234ABCD);
        fill_random_int16(input_mtx1, M * K);
        fill_random_int16(input_mtx2, K * N_MAX);
        // Ensure output and reference buffers start clean
        std::fill(std::begin(output), std::end(output), 0);
        std::fill(std::begin(ref_output), std::end(ref_output), 0);
    }
};

/* -------------------------------------------------------------------------- */
/* Parameterized test – varies the column count (i) of the second matrix     */
/* -------------------------------------------------------------------------- */
class MatrixMpyAHParamTest : public MatrixMpyAHTest,
                             public ::testing::WithParamInterface<uint32_t> {
};

TEST_P(MatrixMpyAHParamTest, Accuracy) {
    uint32_t n = GetParam();               // number of columns of matrix B
    // Compute reference result for this n
    generate_ref_output(n);

    // Call the function under test
    qhblas_hvx_aw_matrix_matrix_mpy_ah(input_mtx1, input_mtx2, output, M, K, n);

    // Verify each element matches the reference
    for (uint32_t idx = 0; idx < M * n; ++idx) {
        EXPECT_EQ(output[idx], ref_output[idx])
            << "Mismatch at index " << idx << " (row " << (idx / n)
            << ", col " << (idx % n) << ")";
    }

    // Reset reference buffer for next iteration (if any)
    std::fill(ref_output, ref_output + M * n, 0);
}

/* Test sizes – a representative subset covering small, medium, and max */
INSTANTIATE_TEST_SUITE_P(
    VaryingColumns,
    MatrixMpyAHParamTest,
    ::testing::Values(1u, 8u, 64u, 128u, 256u, 512u));

/* -------------------------------------------------------------------------- */
/* Edge‑case test: zero dimensions (should produce no output / no crash)     */
/* -------------------------------------------------------------------------- */
TEST_F(MatrixMpyAHTest, ZeroDimensions) {
    // All dimensions zero – function should simply return without touching output
    qhblas_hvx_aw_matrix_matrix_mpy_ah(nullptr, nullptr, nullptr, 0, 0, 0);
    SUCCEED();  // If we reach here, no crash occurred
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
