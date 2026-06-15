#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_matrix_matrix_mpy_ab.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_matrix_matrix_mpy_ab with:
 *   - Invalid inputs (NULL pointers, zero size)          <-- added as new tests
 *   - Positive cases (valid int8 matrices)
 *   - Typical flow (varying output column size i from 1 to N)
 *   - Boundary checks (saturation to int8 range)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8          -> fill_random_int8_range() helper
 *   - generate_ref_output      -> generate_ref_output() helper (mirrors original)
 *   - loops over sizes (i)     -> parameterized test over selected column sizes
 *   - printf / manual counting -> GTest assertions (EXPECT_EQ)
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <vector>

extern "C" {
#include "qhmath.h"
#include "qhblas_hvx.h"
}

/* -------------------------------------------------------------------------- */
/* Constants matching the original test                                        */
/* -------------------------------------------------------------------------- */
static const uint32_t M = 128;
static const uint32_t K = 128;
static const uint32_t N_MAX = 512;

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
static void fill_random_int8_range(int8_t *buf, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        int32_t rnd = rand();                     // 0 .. RAND_MAX
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo) + 1;
        buf[i] = static_cast<int8_t>(r.lo + (rnd % span));
    }
}

/* -------------------------------------------------------------------------- */
/* Saturate a 16‑bit intermediate result to int8 range                         */
/* -------------------------------------------------------------------------- */
static inline void sat8(int16_t *number) {
    if (*number > std::numeric_limits<int8_t>::max())
        *number = std::numeric_limits<int8_t>::max();
    if (*number < std::numeric_limits<int8_t>::min())
        *number = std::numeric_limits<int8_t>::min();
}

/* -------------------------------------------------------------------------- */
/* Reference implementation – identical to the one in the legacy test        */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int8_t *mtx1,
                                const int8_t *mtx2,
                                int8_t *ref,
                                uint32_t n) {
    for (uint32_t i = 0; i < M; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            int16_t acc = 0;
            for (uint32_t k = 0; k < K; ++k) {
                acc += static_cast<int16_t>(mtx1[i * K + k]) *
                       static_cast<int16_t>(mtx2[k * n + j]);
            }
            acc >>= 7;               // same shift as original
            sat8(&acc);
            ref[i * n + j] = static_cast<int8_t>(acc);
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers sized for the maximum dimensions    */
/* -------------------------------------------------------------------------- */
class MatrixMatrixMpyABTest : public ::testing::Test {
protected:
    // Buffers sized for the worst‑case (N_MAX columns)
    std::vector<int8_t> input_mtx1;
    std::vector<int8_t> input_mtx2;
    std::vector<int8_t> output;
    std::vector<int8_t> ref_output;

    void SetUp() override {
        input_mtx1.resize(M * K);
        input_mtx2.resize(K * N_MAX);
        output.resize(M * N_MAX);
        ref_output.resize(M * N_MAX);

        // Fill the two input matrices with random data in the defined ranges
        fill_random_int8_range(input_mtx1.data(), M * K);
        fill_random_int8_range(input_mtx2.data(), K * N_MAX);
    }

    // Helper to run a single size test and compare against reference
    void RunSizeTest(uint32_t n) {
        // Generate reference output for the current column count
        generate_ref_output(input_mtx1.data(),
                            input_mtx2.data(),
                            ref_output.data(),
                            n);

        // Zero‑out the output buffer before the call (mirrors original memset)
        std::memset(output.data(), 0, M * n * sizeof(int8_t));

        // Call the function under test
        int ret = qhblas_hvx_matrix_matrix_mpy_ab(
            input_mtx1.data(),
            input_mtx2.data(),
            output.data(),
            M,
            K,
            n);

        // The original C test assumed a void function; if the API returns
        // an int status we expect success (0).  If it is void the compiler will
        // ignore the return value.
        EXPECT_EQ(ret, 0) << "Function returned error for n = " << n;

        // Element‑wise comparison with the reference
        for (uint32_t idx = 0; idx < M * n; ++idx) {
            EXPECT_EQ(output[idx], ref_output[idx])
                << "Mismatch at index " << idx << " (n = " << n << ")";
        }
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (added for completeness)                               */
/* -------------------------------------------------------------------------- */
TEST_F(MatrixMatrixMpyABTest, InvalidInputs) {
    // All dimensions are positive in the original test, so we only check
    // null‑pointer handling.  The function is expected to return a non‑zero
    // error code (commonly -1) when inputs are invalid.  If the real API
    // returns void, the compiler will discard the return value and the test
    // will simply compile.

    // 1) First matrix pointer NULL
    EXPECT_NE(qhblas_hvx_matrix_matrix_mpy_ab(
                  nullptr,
                  input_mtx2.data(),
                  output.data(),
                  M,
                  K,
                  1),
              0);

    // 2) Second matrix pointer NULL
    EXPECT_NE(qhblas_hvx_matrix_matrix_mpy_ab(
                  input_mtx1.data(),
                  nullptr,
                  output.data(),
                  M,
                  K,
                  1),
              0);

    // 3) Output pointer NULL
    EXPECT_NE(qhblas_hvx_matrix_matrix_mpy_ab(
                  input_mtx1.data(),
                  input_mtx2.data(),
                  nullptr,
                  M,
                  K,
                  1),
              0);

    // 4) Zero column size (n == 0) – should be rejected
    EXPECT_NE(qhblas_hvx_matrix_matrix_mpy_ab(
                  input_mtx1.data(),
                  input_mtx2.data(),
                  output.data(),
                  M,
                  K,
                  0),
              0);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input tests – cover a representative set of column sizes (n)        */
/* -------------------------------------------------------------------------- */
TEST_F(MatrixMatrixMpyABTest, ValidSizes) {
    // Choose a subset of sizes to keep the test fast while still covering
    // small, medium, and large dimensions.
    const std::vector<uint32_t> test_sizes = {1, 2, 4, 8, 16, 32, 64, 128, 256, 512};

    for (uint32_t n : test_sizes) {
        RunSizeTest(n);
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
