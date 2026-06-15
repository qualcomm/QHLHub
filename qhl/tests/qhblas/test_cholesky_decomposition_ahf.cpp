#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_cholesky_decomposition_ahf.c:
 * ---------------------------------------------------------------
 * Original logic tested qhblas_hvx_cholesky_decomposition_ahf with:
 *   - Positive cases (valid symmetric positive‑definite matrices)
 *   - Typical flow (sizes 1 … 300, random values)
 *   - Boundary checks (tolerance 0.05 on each element)
 *
 * Original macros/logic and replacements:
 *   - generate_input()      -> static helper generate_input()
 *   - generate_ref_output() -> static helper generate_ref_output()
 *   - dotprod()             -> static helper dotprod()
 *   - Loop over sizes       -> Parameterized test over a representative set
 *   - Manual error counting -> EXPECT_NEAR assertions per element
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>

#include "qhmath.h"
#include "qhblas_hvx.h"

#ifndef M
#define M 300
#endif

#ifndef TOLERANCE
#define TOLERANCE 0.05f
#endif

/* -------------------------------------------------------------------------- */
/* Buffers (static to avoid stack overflow)                                   */
/* -------------------------------------------------------------------------- */
static __fp16 input_mtx1[M * M];
static __fp16 output[M * M];
static __fp16 ref_output[M * M];

/* -------------------------------------------------------------------------- */
/* Helper: generate a symmetric positive‑definite matrix                     */
/* -------------------------------------------------------------------------- */
static void generate_input(uint32_t m) {
    const float lo = 1.0f;
    const float hi = 2.0f;

    for (size_t i = 0; i < m; ++i) {
        for (size_t j = 0; j < m; ++j) {
            if (j <= i) {
                float rnd = lo + (hi - lo) * (static_cast<float>(rand()) /
                                             static_cast<float>(RAND_MAX));
                __fp16 val = static_cast<__fp16>(rnd);
                if (j == i) {
                    val = static_cast<__fp16>(val * (i + m));
                }
                input_mtx1[i * m + j] = val;
                input_mtx1[j * m + i] = val;
            }
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Helper: dot product used by reference implementation                        */
/* -------------------------------------------------------------------------- */
static float dotprod(const __fp16 *a, const __fp16 *b, int begin, int end) {
    float sum = 0.0f;
    for (int i = begin; i < end; ++i) {
        sum += static_cast<float>(a[i]) * static_cast<float>(b[i]);
    }
    return sum;
}

/* -------------------------------------------------------------------------- */
/* Helper: generate reference Cholesky output (scalar algorithm)              */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(uint32_t m) {
    for (int i = 0; i < static_cast<int>(m); ++i) {
        for (int j = 0; j <= i; ++j) {
            float sum = dotprod(&ref_output[i * m], &ref_output[j * m], 0, j);
            if (i == j) {
                float diff = static_cast<float>(input_mtx1[i * m + i]) - sum;
                ref_output[i * m + j] = static_cast<__fp16>(qhmath_sqrt_f(diff));
            } else {
                float diff = static_cast<float>(input_mtx1[i * m + j]) - sum;
                ref_output[i * m + j] = static_cast<__fp16>((1.0f /
                                            static_cast<float>(ref_output[j * m + j])) * diff);
            }
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – reusable buffers and helpers                                 */
/* -------------------------------------------------------------------------- */
class CholeskyDecompositionTest : public ::testing::Test {
protected:
    void SetUp() override {
        // Ensure deterministic randomness for reproducibility
        srand(0);
    }

    // Helper to compare output vs reference for a given size
    void Verify(uint32_t size) {
        // generate data
        generate_input(size);
        // zero‑initialize reference buffer before filling (mirrors original)
        std::memset(ref_output, 0, size * size * sizeof(__fp16));
        generate_ref_output(size);

        // call the HVX implementation
        qhblas_hvx_cholesky_decomposition_ahf(input_mtx1, output, size);

        // element‑wise comparison
        for (uint32_t idx = 0; idx < size * size; ++idx) {
            float ref = static_cast<float>(ref_output[idx]);
            float out = static_cast<float>(output[idx]);
            float err = std::fabs(ref - out);
            EXPECT_LE(err, TOLERANCE)
                << "Mismatch at index " << idx
                << " (size " << size << "x" << size << "): "
                << "expected " << ref << ", got " << out;
        }

        // clean buffers for next iteration
        std::memset(output, 0, size * size * sizeof(__fp16));
        std::memset(ref_output, 0, size * size * sizeof(__fp16));
    }
};

/* -------------------------------------------------------------------------- */
/* Parameterized test – a representative subset of matrix sizes               */
/* -------------------------------------------------------------------------- */
class CholeskyParamTest :
    public CholeskyDecompositionTest,
    public ::testing::WithParamInterface<uint32_t> {};

TEST_P(CholeskyParamTest, Accuracy) {
    uint32_t sz = GetParam();
    Verify(sz);
}

// Test sizes: small, medium, large, and the maximum defined in the original test
INSTANTIATE_TEST_SUITE_P(
    MatrixSizes,
    CholeskyParamTest,
    ::testing::Values(1u, 2u, 5u, 10u, 50u, 100u, 200u, 300u));

/* -------------------------------------------------------------------------- */
/* Stand‑alone main (optional – required only when not using external runner)*/
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
