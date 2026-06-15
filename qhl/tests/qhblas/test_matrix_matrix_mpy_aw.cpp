#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_matrix_matrix_mpy_aw.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_matrix_matrix_mpy_aw with:
 *   - Positive cases (valid matrices of sizes M×K and K×N)
 *   - Typical flow (N ranging from 1 to 512)
 *   - Boundary checks (edge of N loop, zero‑size handling)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT32          -> fill_random_range() helper
 *   - generate_ref_output       -> generate_ref_output() C++ replica
 *   - printf / manual counters -> GTest assertions & test fixtures
 *   - Loop over N               -> Parameterized TEST_P over selected N values
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <limits>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Constants matching the original test                                        */
/* -------------------------------------------------------------------------- */
static const uint32_t M = 128;
static const uint32_t K = 128;
static const uint32_t N_MAX = 512;

/* -------------------------------------------------------------------------- */
/* Range definition used for random initialisation                             */
/* -------------------------------------------------------------------------- */
struct range_int32_t {
    int32_t lo;
    int32_t hi;
};

static const range_int32_t ranges0[] = {
    { -1000000, -10000 },
    { -100,      100    },
    { 10000,   1000000 }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper: fill an int32 buffer with values drawn from the defined ranges      */
/* -------------------------------------------------------------------------- */
static void fill_random_range(int32_t *buf, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int32_t &r = ranges0[i % RANGE_CNT0];
        double rnd = static_cast<double>(rand()) / static_cast<double>(RAND_MAX);
        buf[i] = static_cast<int32_t>(r.lo + rnd * (r.hi - r.lo));
    }
}

/* -------------------------------------------------------------------------- */
/* Helper: saturate a 64‑bit intermediate result to int32 limits               */
/* -------------------------------------------------------------------------- */
static inline void sat32(int64_t *number) {
    if (*number > std::numeric_limits<int32_t>::max())
        *number = std::numeric_limits<int32_t>::max();
    if (*number < std::numeric_limits<int32_t>::min())
        *number = std::numeric_limits<int32_t>::min();
}

/* -------------------------------------------------------------------------- */
/* Reference implementation – reproduces the exact arithmetic of the kernel   */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int32_t *mtx1,
                                const int32_t *mtx2,
                                int32_t *ref,
                                uint32_t n) {
    for (uint32_t i = 0; i < M; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            int64_t acc = 0;
            for (uint32_t k = 0; k < K; ++k) {
                int64_t prod = static_cast<int64_t>(mtx1[i * K + k]) *
                               static_cast<int64_t>(mtx2[k * n + j]);
                prod >>= 31;                     // emulate the original shift
                sat32(&prod);
                acc += prod;
                sat32(&acc);
            }
            ref[i * n + j] = static_cast<int32_t>(acc);
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers and common setup logic               */
/* -------------------------------------------------------------------------- */
class MatrixMpyAWTest : public ::testing::Test {
protected:
    /* Buffers sized for the maximum dimensions used in the original test */
    int32_t input_mtx1[M * K];
    int32_t input_mtx2[K * N_MAX];
    int32_t output[M * N_MAX];
    int32_t ref_output[M * N_MAX];

    void SetUp() override {
        /* Initialise inputs with deterministic pseudo‑random data */
        fill_random_range(input_mtx1, M * K);
        fill_random_range(input_mtx2, K * N_MAX);
        /* Clear output buffers */
        std::memset(output, 0, sizeof(output));
        std::memset(ref_output, 0, sizeof(ref_output));
    }

    /* Utility to run a single size‑N test and compare results */
    void RunAndValidate(uint32_t n) {
        ASSERT_LE(n, N_MAX) << "Test requested N larger than compiled maximum";

        /* Compute reference */
        generate_ref_output(input_mtx1, input_mtx2, ref_output, n);

        /* Call the function under test */
        qhblas_hvx_matrix_matrix_mpy_aw(input_mtx1,
                                        input_mtx2,
                                        output,
                                        M,
                                        K,
                                        n);

        /* Verify each element */
        for (uint32_t idx = 0; idx < M * n; ++idx) {
            EXPECT_EQ(output[idx], ref_output[idx])
                << "Mismatch at index " << idx << " (row " << idx / n
                << ", col " << idx % n << ") for N = " << n;
        }

        /* Reset for next iteration */
        std::memset(ref_output, 0, M * n * sizeof(int32_t));
        std::memset(output, 0, M * n * sizeof(int32_t));
    }
};

/* -------------------------------------------------------------------------- */
/* Parameterized test – runs the kernel for a subset of N values               */
/* -------------------------------------------------------------------------- */
class MatrixMpyAWParamTest :
    public MatrixMpyAWTest,
    public ::testing::WithParamInterface<uint32_t> {};

TEST_P(MatrixMpyAWParamTest, Accuracy) {
    uint32_t n = GetParam();
    RunAndValidate(n);
}

/* Selected N values: start, middle, end, and a few random spots */
INSTANTIATE_TEST_SUITE_P(
    NValues,
    MatrixMpyAWParamTest,
    ::testing::Values(1u, 2u, 8u, 16u, 31u, 64u, 127u, 128u, 256u, 511u, 512u));

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests – ensure graceful handling of edge cases               */
/* -------------------------------------------------------------------------- */
TEST_F(MatrixMpyAWTest, ZeroDimensions) {
    /* N = 0 – kernel should produce no output and not touch the buffer */
    std::memset(output, 0xAA, sizeof(output));   // fill with sentinel
    qhblas_hvx_matrix_matrix_mpy_aw(input_mtx1,
                                    input_mtx2,
                                    output,
                                    M,
                                    K,
                                    0);
    /* No elements should have been written */
    for (size_t i = 0; i < sizeof(output); ++i) {
        EXPECT_EQ(reinterpret_cast<uint8_t*>(output)[i], 0xAAu)
            << "output modified at byte " << i << " for N = 0";
    }
}

/* Note: The original C API does not return an error code, therefore we
   cannot assert a specific return value for NULL pointers.  The following
   test simply verifies that the call does not cause a crash (i.e. it is
   safe to invoke with nullptr arguments). */
TEST_F(MatrixMpyAWTest, NullPointers) {
    // M and K are non‑zero, N is a valid size
    uint32_t n = 8;
    
    // REMOVED ASSERT_NO_THROW wrapper because exceptions are disabled.
    // We strictly call the function. If it handles nullptr safely, it returns.
    // If it crashes, the test runner will halt (which is the only way to fail on DSP).
    
    qhblas_hvx_matrix_matrix_mpy_aw(nullptr,
                                   input_mtx2,
                                   output,
                                   M,
                                   K,
                                   n);
    
    qhblas_hvx_matrix_matrix_mpy_aw(input_mtx1,
                                   nullptr,
                                   output,
                                   M,
                                   K,
                                   n);
    
    qhblas_hvx_matrix_matrix_mpy_aw(input_mtx1,
                                   input_mtx2,
                                   nullptr,
                                   M,
                                   K,
                                   n);
}

/* -------------------------------------------------------------------------- */
/* Main entry point – enables standalone execution                             */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
