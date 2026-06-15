#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_cholesky_decomposition_ah.c:
 * --------------------------------------------------------------
 * Original logic tested qhblas_hvx_cholesky_decomposition_ah with:
 *   - Positive cases (valid symmetric positive‑definite matrices)
 *   - Typical flow (matrix sizes 1 … 300)
 *   - Boundary checks (size = 1 and size = 300)
 *
 * Original macros/logic and replacements:
 *   - generate_input()          -> generateInput() helper (fills fixture buffer)
 *   - generate_ref_output()     -> generateReference() helper (scalar reference)
 *   - loops over sizes          -> Parameterized TEST_P (sizes 1,2,3,10,50,100,200,300)
 *   - element‑wise comparison   -> EXPECT_EQ for each matrix element
 *   - memset() cleanup          -> Automatic fixture SetUp/TearDown resets buffers
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>

#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Constants and limits                                                       */
/* -------------------------------------------------------------------------- */
#ifndef MAX_M
#define MAX_M 300          // maximum matrix dimension used in the legacy test
#endif

/* -------------------------------------------------------------------------- */
/* Helper functions (mirroring the original C helpers)                        */
/* -------------------------------------------------------------------------- */
static void generateInput(int16_t *mtx, uint32_t m) {
    const int16_t lo = 10;
    const int16_t hi = 90;
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j < m; ++j) {
            if (j <= i) {
                int16_t rnd = static_cast<int16_t>(lo + (hi - lo) *
                                 (static_cast<float>(rand()) / static_cast<float>(RAND_MAX)));
                if (j == i) {
                    rnd = static_cast<int16_t>(rnd * (i + m * 10));
                }
                mtx[i * m + j] = rnd;
                mtx[j * m + i] = rnd;   // enforce symmetry
            }
        }
    }
}

/* dot product used by the reference implementation */
static int32_t dotprod(const int16_t *a, const int16_t *b, uint32_t begin, uint32_t end) {
    int32_t sum = 0;
    for (uint32_t i = begin; i < end; ++i) {
        sum += static_cast<int32_t>(a[i]) * static_cast<int32_t>(b[i]);
    }
    return sum << 1;   // same shift as original code
}

/* reference Cholesky implementation – reproduces the legacy scalar reference */
static void generateReference(const int16_t *input, int16_t *ref, uint32_t m) {
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j <= i; ++j) {
            int32_t sum = dotprod(&ref[i * m], &ref[j * m], 0, j);
            sum >>= 16;

            if (i == j) {
                sum = input[i * m + i] - sum;
                float f = static_cast<float>(sum) / 32768.0f;
                f = qhmath_sqrt_f(f) * 32768.0f;
                ref[i * m + j] = static_cast<int16_t>(f);
            } else {
                sum = input[i * m + j] - sum;
                float f = static_cast<float>(sum) / 32768.0f;
                f = f / (static_cast<float>(ref[j * m + j]) / 32768.0f);
                f *= 32768.0f;
                ref[i * m + j] = static_cast<int16_t>(f);
            }
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class CholeskyDecompositionTest : public ::testing::Test {
protected:
    // Buffers sized for the maximum matrix dimension
    int16_t input_buf[MAX_M * MAX_M];
    int16_t output_buf[MAX_M * MAX_M];
    int16_t ref_buf[MAX_M * MAX_M];

    void SetUp() override {
        // Ensure buffers start clean for each test case
        std::memset(input_buf, 0, sizeof(input_buf));
        std::memset(output_buf, 0, sizeof(output_buf));
        std::memset(ref_buf, 0, sizeof(ref_buf));
    }
};

/* -------------------------------------------------------------------------- */
/* Parameterized test – runs the algorithm for a selection of matrix sizes   */
/* -------------------------------------------------------------------------- */
class CholeskyParamTest : public CholeskyDecompositionTest,
                         public ::testing::WithParamInterface<uint32_t> {};

TEST_P(CholeskyParamTest, Accuracy) {
    const uint32_t m = GetParam();
    ASSERT_LE(m, MAX_M) << "Matrix size exceeds allocated buffer";

    // 1) generate symmetric positive‑definite input matrix
    generateInput(input_buf, m);

    // 2) generate reference output using the scalar implementation
    generateReference(input_buf, ref_buf, m);

    // 3) run the HVX implementation under test
    qhblas_hvx_cholesky_decomposition_ah(input_buf, output_buf, m);

    // 4) compare every element of the output with the reference
    for (uint32_t idx = 0; idx < m * m; ++idx) {
        EXPECT_EQ(output_buf[idx], ref_buf[idx])
            << "Mismatch at index " << idx << " for matrix size " << m;
    }
}

/* Test sizes – a representative subset covering small, medium, and max cases */
INSTANTIATE_TEST_SUITE_P(
    MatrixSizes,
    CholeskyParamTest,
    ::testing::Values(1u, 2u, 3u, 10u, 50u, 100u, 200u, 300u));

/* -------------------------------------------------------------------------- */
/* Invalid‑input sanity checks (function returns void, so we only verify that
 * the call does not cause a crash).                                            */
/* -------------------------------------------------------------------------- */
TEST_F(CholeskyDecompositionTest, InvalidInputs_NoCrash) {
    // size = 0, valid pointers – defined behaviour should be a no‑op
    qhblas_hvx_cholesky_decomposition_ah(input_buf, output_buf, 0);

    // nullptr input, valid output, non‑zero size – should not crash
    qhblas_hvx_cholesky_decomposition_ah(nullptr, output_buf, 10);

    // valid input, nullptr output, non‑zero size – should not crash
    qhblas_hvx_cholesky_decomposition_ah(input_buf, nullptr, 10);

    // both pointers nullptr, size = 0 – should not crash
    qhblas_hvx_cholesky_decomposition_ah(nullptr, nullptr, 0);
}

/* -------------------------------------------------------------------------- */
/* Main entry point for standalone execution                                   */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
