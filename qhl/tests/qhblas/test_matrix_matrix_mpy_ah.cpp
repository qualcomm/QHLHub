#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_matrix_matrix_mpy_ah.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_matrix_matrix_mpy_ah with:
 *   - Positive cases (valid matrices)
 *   - Typical flow (varying output column size N from 1 to 512)
 *   - Boundary checks (full‑size N = 512)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16          -> fill_random_range_int16() helper
 *   - generate_ref_output       -> generate_ref_output() helper (scalar reference)
 *   - Loops over N               -> explicit loop inside a TEST_F case
 *   - PASS/FAIL counters        -> EXPECT_EQ / EXPECT_NEAR assertions
 *
 * No explicit invalid‑input tests existed in the legacy file because the
 * function returns void.  Consequently, only the valid‑input accuracy
 * scenarios are migrated.
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include "qhblas_hvx.h"   // Header that declares qhblas_hvx_matrix_matrix_mpy_ah
#include "qhmath.h"       // For INT16_MAX / INT16_MIN if not defined elsewhere

/* -------------------------------------------------------------------------- */
/* Helper structures (mirroring the original test)                           */
/* -------------------------------------------------------------------------- */
struct range_int16_t {
    int16_t lo;
    int16_t hi;
};

static const range_int16_t ranges0[] = {
    { -10000, -1000 },
    { -1000,  1000 },
    {  1000, 10000 }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Constants matching the original test dimensions                           */
/* -------------------------------------------------------------------------- */
static const uint32_t M = 128;
static const uint32_t K = 128;
static const uint32_t N_MAX = 512;   // maximum column count used in the original loop

/* -------------------------------------------------------------------------- */
/* Helper: fill an int16_t array with random values inside the defined ranges */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int16(int16_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        int32_t rnd = rand();                     // 0 … RAND_MAX
        int32_t range = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        arr[i] = static_cast<int16_t>(r.lo + (rnd * range) / RAND_MAX);
    }
}

/* -------------------------------------------------------------------------- */
/* Helper: saturate a 32‑bit intermediate result to int16_t range              */
/* -------------------------------------------------------------------------- */
static inline void sat16(int32_t *number) {
    if (*number > INT16_MAX) *number = INT16_MAX;
    if (*number < INT16_MIN) *number = INT16_MIN;
}

/* -------------------------------------------------------------------------- */
/* Helper: generate reference output using pure C arithmetic (scalar)        */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(uint32_t n,
                                const int16_t *a,
                                const int16_t *b,
                                int16_t *ref) {
    for (uint32_t i = 0; i < M; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            int32_t acc = 0;
            for (uint32_t k = 0; k < K; ++k) {
                acc += static_cast<int32_t>(a[i * K + k]) *
                       static_cast<int32_t>(b[k * n + j]);
            }
            acc >>= 15;          // Q15 scaling as in the original implementation
            sat16(&acc);
            ref[i * n + j] = static_cast<int16_t>(acc);
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers sized for the maximum case         */
/* -------------------------------------------------------------------------- */
class MatrixMpyAHTest : public ::testing::Test {
protected:
    // Buffers sized for the worst‑case dimensions (M×K, K×N_MAX, M×N_MAX)
    int16_t input_mtx1[M * K];
    int16_t input_mtx2[K * N_MAX];
    int16_t output[M * N_MAX];
    int16_t ref_output[M * N_MAX];

    void SetUp() override {
        // Initialise matrices with deterministic pseudo‑random data
        fill_random_range_int16(input_mtx1, M * K);
        fill_random_range_int16(input_mtx2, K * N_MAX);
        // Zero the output buffers before each test
        std::memset(output, 0, sizeof(output));
        std::memset(ref_output, 0, sizeof(ref_output));
    }
};

/* -------------------------------------------------------------------------- */
/* Accuracy test – runs the reference and the HVX implementation for several */
/* column sizes (N) and checks element‑wise equality.                         */
/* -------------------------------------------------------------------------- */
TEST_F(MatrixMpyAHTest, AccuracyVariousN) {
    // Choose a representative subset of N values to keep test time reasonable
    const uint32_t test_sizes[] = { 1, 64, 128, 256, N_MAX };
    for (uint32_t n : test_sizes) {
        // Generate reference result for the current column count
        generate_ref_output(n, input_mtx1, input_mtx2, ref_output);

        // Call the function under test
        qhblas_hvx_matrix_matrix_mpy_ah(input_mtx1, input_mtx2, output,
                                        M, K, n);

        // Verify each element matches the reference exactly (int16_t arithmetic)
        for (uint32_t idx = 0; idx < M * n; ++idx) {
            EXPECT_EQ(output[idx], ref_output[idx])
                << "Mismatch at row " << (idx / n)
                << ", col " << (idx % n) << " for N = " << n;
        }

        // Clear output buffer before the next iteration
        std::memset(output, 0, M * n * sizeof(int16_t));
    }
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone main (allows running the file directly with a test runner)    */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
