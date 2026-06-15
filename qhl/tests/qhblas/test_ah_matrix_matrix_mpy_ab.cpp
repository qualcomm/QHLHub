#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_ah_matrix_matrix_mpy_ab.c:
 * ------------------------------------------------------------
 * Original logic tested qhblas_hvx_ah_matrix_matrix_mpy_ab with:
 *   - Invalid inputs (NULL pointers, zero dimensions) – added in migration
 *   - Positive cases (valid matrices)
 *   - Typical flow (varying output column sizes from 1 to N)
 *   - Boundary checks (minimum and maximum column sizes)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8          -> fill_random_range_int8() helper
 *   - generate_ref_output      -> generate_ref_output() helper (identical algorithm)
 *   - loops over sizes (i)     -> parameterized test over selected column sizes
 *   - printf / pass‑fail count -> GTest assertions (EXPECT_EQ)
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Constants matching the original test                                        */
/* -------------------------------------------------------------------------- */
static const uint32_t M = 128;
static const uint32_t K = 128;
static const uint32_t N_MAX = 512;   // maximum column count used in original loop

/* -------------------------------------------------------------------------- */
/* Range definition for random int8 generation                                 */
/* -------------------------------------------------------------------------- */
struct range_int8_t {
    int8_t lo;
    int8_t hi;
};

static const range_int8_t ranges0[] = {
    { -100, -10 },
    { -10,  10 },
    {  10, 100 }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper: fill an int8 buffer with pseudo‑random values inside the ranges      */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int8(int8_t *buf, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        int32_t rnd = rand();                     // 0 … RAND_MAX
        int32_t range = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo) + 1;
        buf[i] = static_cast<int8_t>(r.lo + (rnd % range));
    }
}

/* -------------------------------------------------------------------------- */
/* Saturate a 32‑bit intermediate result to int16 range                         */
/* -------------------------------------------------------------------------- */
static inline void sat16(int32_t *number) {
    if (*number > INT16_MAX) *number = INT16_MAX;
    if (*number < INT16_MIN) *number = INT16_MIN;
}

/* -------------------------------------------------------------------------- */
/* Reference implementation – reproduces the expected output for a given n   */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int8_t *mtx1,
                                const int8_t *mtx2,
                                int16_t *ref,
                                uint32_t n) {
    for (uint32_t i = 0; i < M; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            int32_t acc = 0;
            for (uint32_t k = 0; k < K; ++k) {
                int32_t prod = static_cast<int32_t>(mtx1[i * K + k]) *
                               static_cast<int32_t>(mtx2[k * n + j]);
                prod <<= 1;                     // left shift as in original code
                acc += prod;
                sat16(&acc);
            }
            ref[i * n + j] = static_cast<int16_t>(acc);
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers sized for the maximum case          */
/* -------------------------------------------------------------------------- */
class AhMatrixMatrixMpyAbTest : public ::testing::Test {
protected:
    // Buffers sized for the worst‑case dimensions
    int8_t  input_mtx1[M * K];
    int8_t  input_mtx2[K * N_MAX];
    int16_t output[M * N_MAX];
    int16_t ref_output[M * N_MAX];

    void SetUp() override {
        // Populate matrices with deterministic pseudo‑random data
        fill_random_range_int8(input_mtx1, M * K);
        fill_random_range_int8(input_mtx2, K * N_MAX);
        // Zero‑initialize output buffers
        std::memset(output, 0, sizeof(output));
        std::memset(ref_output, 0, sizeof(ref_output));
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (NULL pointers / zero dimensions)                      */
/* -------------------------------------------------------------------------- */
TEST_F(AhMatrixMatrixMpyAbTest, NullPointers) {
    // All pointers NULL, non‑zero dimensions
    EXPECT_EQ(qhblas_hvx_ah_matrix_matrix_mpy_ab(nullptr, input_mtx2, output,
                                                M, K, N_MAX), -1);
    EXPECT_EQ(qhblas_hvx_ah_matrix_matrix_mpy_ab(input_mtx1, nullptr, output,
                                                M, K, N_MAX), -1);
    EXPECT_EQ(qhblas_hvx_ah_matrix_matrix_mpy_ab(input_mtx1, input_mtx2, nullptr,
                                                M, K, N_MAX), -1);
}

TEST_F(AhMatrixMatrixMpyAbTest, ZeroDimensions) {
    // Zero rows, columns or inner dimension – expect failure
    EXPECT_EQ(qhblas_hvx_ah_matrix_matrix_mpy_ab(input_mtx1, input_mtx2, output,
                                                0, K, N_MAX), -1);
    EXPECT_EQ(qhblas_hvx_ah_matrix_matrix_mpy_ab(input_mtx1, input_mtx2, output,
                                                M, 0, N_MAX), -1);
    EXPECT_EQ(qhblas_hvx_ah_matrix_matrix_mpy_ab(input_mtx1, input_mtx2, output,
                                                M, K, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input tests – iterate over a representative set of column sizes      */
/* -------------------------------------------------------------------------- */
TEST_F(AhMatrixMatrixMpyAbTest, VaryingColumnSizes) {
    // Representative column counts (including boundaries)
    const std::vector<uint32_t> col_sizes = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512};

    for (uint32_t n : col_sizes) {
        // Generate reference output for current column count
        std::memset(ref_output, 0, M * n * sizeof(int16_t));
        generate_ref_output(input_mtx1, input_mtx2, ref_output, n);

        // Call the function under test
        int ret = qhblas_hvx_ah_matrix_matrix_mpy_ab(input_mtx1,
                                                    input_mtx2,
                                                    output,
                                                    M, K, n);
        EXPECT_EQ(ret, 0) << "Function returned error for n=" << n;

        // Verify each element
        for (uint32_t idx = 0; idx < M * n; ++idx) {
            EXPECT_EQ(output[idx], ref_output[idx])
                << "Mismatch at index " << idx << " for n=" << n;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone test runner (optional – required if compiled without external */
/* test harness)                                                               */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
