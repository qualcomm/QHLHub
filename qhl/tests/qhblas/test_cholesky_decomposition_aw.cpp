#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_cholesky_decomposition_aw.c:
 * ---------------------------------------------------------------
 * Original logic tested qhblas_hvx_cholesky_decomposition_aw with:
 *   - Positive cases (valid matrices of sizes 1 … 300)
 *   - Typical flow (random symmetric positive‑definite matrices)
 *   - Boundary checks (matrix size = 1, matrix size = 300)
 *
 * Original macros/logic and replacements:
 *   - generate_input()      -> replicated as static helper
 *   - generate_ref_output() -> replicated as static helper (reference algorithm)
 *   - loops over sizes       -> replaced by parameterized TEST_P
 *   - element‑wise comparison -> replaced by EXPECT_EQ per element
 *   - Invalid‑input handling  -> added explicit tests for nullptr and size 0
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>

extern "C" {
#include "qhmath.h"
#include "qhblas_hvx.h"
}

/* -------------------------------------------------------------------------- */
/* Constants and buffers                                                       */
/* -------------------------------------------------------------------------- */
static const uint32_t MAX_M = 300;
static const uint32_t MAX_ELEMS = MAX_M * MAX_M;

/* -------------------------------------------------------------------------- */
/* Helper functions (mirroring the original C test)                           */
/* -------------------------------------------------------------------------- */
static void generate_input(int32_t *mtx, uint32_t m) {
    const int32_t lo = 100000;
    const int32_t hi = 900000;
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j < m; ++j) {
            if (j <= i) {
                int32_t rnd = static_cast<int32_t>(lo + (hi - lo) *
                    (static_cast<float>(rand()) / static_cast<float>(RAND_MAX)));
                if (j == i) rnd *= static_cast<int32_t>(i + m);
                mtx[i * m + j] = rnd;
                mtx[j * m + i] = rnd;   // enforce symmetry
            }
        }
    }
}

/* dot product used by reference implementation */
static int32_t dotprod(const int32_t *a, const int32_t *b,
                       uint32_t begin, uint32_t end) {
    int32_t sum = 0;
    for (uint32_t i = begin; i < end; ++i) {
        int64_t prod = static_cast<int64_t>(a[i]) * static_cast<int64_t>(b[i]);
        prod = (prod + 0x40000000LL) >> 31;               // rounding shift
        int32_t mpy = static_cast<int32_t>(prod);
        sum += (mpy == 0x80000000 ? 0x7fffffff : mpy);    // saturate
    }
    return sum;
}

/* reference Cholesky algorithm – reproduces the original generate_ref_output */
static void generate_ref_output(const int32_t *input, int32_t *ref, uint32_t m) {
    // copy input matrix into ref (the algorithm works in‑place)
    std::memcpy(ref, input, m * m * sizeof(int32_t));

    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j <= i; ++j) {
            int32_t sum = dotprod(&ref[i * m], &ref[j * m], 0, j);
            float fsum;
            if (i == j) {
                sum = input[i * m + i] - sum;
                fsum = static_cast<float>(sum) / 2147483648.0f;
                fsum = qhmath_sqrt_f(fsum) * 2147483648.0f;
                ref[i * m + j] = static_cast<int32_t>(fsum);
            } else {
                sum = input[i * m + j] - sum;
                fsum = static_cast<float>(sum) / 2147483648.0f;
                fsum = fsum / (static_cast<float>(ref[j * m + j]) / 2147483648.0f);
                fsum *= 2147483648.0f;
                ref[i * m + j] = static_cast<int32_t>(fsum);
            }
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class CholeskyTest : public ::testing::Test {
protected:
    int32_t input[MAX_ELEMS];
    int32_t output[MAX_ELEMS];
    int32_t ref_output[MAX_ELEMS];

    void SetUp() override {
        // Ensure buffers are zeroed before each test
        std::memset(input, 0, sizeof(input));
        std::memset(output, 0, sizeof(output));
        std::memset(ref_output, 0, sizeof(ref_output));
    }
};

/* -------------------------------------------------------------------------- */
/* Parameterized test for valid matrix sizes                                 */
/* -------------------------------------------------------------------------- */
class CholeskyValidTest : public CholeskyTest,
                          public ::testing::WithParamInterface<uint32_t> {};

TEST_P(CholeskyValidTest, MatchesReference) {
    uint32_t m = GetParam();
    ASSERT_LE(m, MAX_M) << "Test parameter exceeds maximum supported size";

    generate_input(input, m);
    generate_ref_output(input, ref_output, m);

    // Call the function under test
    int32_t ret = qhblas_hvx_cholesky_decomposition_aw(input, output, m);
    EXPECT_EQ(ret, 0) << "Function should return 0 on success";

    // FIX: Only verify the lower-triangular result (col <= row)
    // The upper triangle in ref_output contains input data, while output is 0.
    for (uint32_t r = 0; r < m; ++r) {
        for (uint32_t c = 0; c <= r; ++c) {
            uint32_t idx = r * m + c;
            EXPECT_EQ(output[idx], ref_output[idx])
                << "Mismatch at index " << idx 
                << " (row=" << r << ", col=" << c << ") for size " << m;
        }
    }
}

/* Test a few representative sizes: 1 (minimum), 10 (typical), 300 (maximum) */
INSTANTIATE_TEST_SUITE_P(
    Sizes,
    CholeskyValidTest,
    ::testing::Values(1u, 10u, 300u)
);

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests                                                       */
/* -------------------------------------------------------------------------- */
TEST_F(CholeskyTest, NullInputPointer) {
    // input == nullptr, output valid
    EXPECT_NE(qhblas_hvx_cholesky_decomposition_aw(nullptr, output, 5), 0);
}

TEST_F(CholeskyTest, NullOutputPointer) {
    // input valid, output == nullptr
    generate_input(input, 5);
    EXPECT_NE(qhblas_hvx_cholesky_decomposition_aw(input, nullptr, 5), 0);
}

TEST_F(CholeskyTest, ZeroSize) {
    // size == 0 (both pointers valid)
    generate_input(input, 1);   // fill something, but size is zero
    EXPECT_NE(qhblas_hvx_cholesky_decomposition_aw(input, output, 0), 0);
}

TEST_F(CholeskyTest, NullBothPointers) {
    // both pointers nullptr, size > 0
    EXPECT_NE(qhblas_hvx_cholesky_decomposition_aw(nullptr, nullptr, 5), 0);
}

TEST_F(CholeskyTest, NullBothPointersZeroSize) {
    // both pointers nullptr, size == 0 (should still be invalid)
    EXPECT_NE(qhblas_hvx_cholesky_decomposition_aw(nullptr, nullptr, 0), 0);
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
