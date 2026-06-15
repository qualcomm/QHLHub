#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_forward_substitution_af.c:
 * ------------------------------------------------------------
 * Original logic tested qhblas_hvx_forward_substitution_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid matrices/vectors)
 *   - Typical flow (random SPD matrices, random RHS)
 *   - Boundary checks (tolerance based error checking)
 *
 * Original macros/logic and replacements:
 *   - generate_input()          -> Helper function generate_input()
 *   - generate_ref_output()     -> Helper function generate_ref_output()
 *   - Manual loops & printf     -> GTest TEST/TEST_F with EXPECT_* assertions
 *   - Tolerance check           -> EXPECT_NEAR with defined TOLERANCE
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Constants                                                                  */
/* -------------------------------------------------------------------------- */
static const uint32_t MAX_M      = 300;          // maximum matrix dimension used in tests
static const float    TOLERANCE  = 0.001f;       // tolerance for output comparison

/* -------------------------------------------------------------------------- */
/* Helper: generate a random SPD matrix and RHS vector                         */
/* -------------------------------------------------------------------------- */
static void generate_input(uint32_t m, float *L, float *b)
{
    const float lo = 1.0f;
    const float hi = 2.0f;
    float random_value;

    // temporary full matrix (will be overwritten by its Cholesky factor)
    float *temp = static_cast<float*>(std::malloc(sizeof(float) * m * m));

    // Fill a symmetric positive‑definite matrix
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j < m; ++j) {
            if (j <= i) {
                random_value = lo + (hi - lo) *
                               (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
                if (j == i) random_value *= (i + m);   // make diagonal dominant
                temp[i * m + j] = random_value;
                temp[j * m + i] = random_value;
            }
        }
    }

    // Compute Cholesky factor L (lower‑triangular) in-place
    qhblas_hvx_cholesky_decomposition_af(temp, L, m);

    // Random RHS vector
    for (uint32_t i = 0; i < m; ++i) {
        random_value = lo + (hi - lo) *
                       (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
        b[i] = random_value;
    }

    std::free(temp);
}

/* -------------------------------------------------------------------------- */
/* Helper: generate reference forward‑substitution output (scalar version)    */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(uint32_t m,
                                const float *L,
                                const float *b,
                                float *ref)
{
    for (uint32_t i = 0; i < m; ++i) {
        float sum = 0.0f;
        for (uint32_t j = 0; j < i; ++j) {
            sum += L[i * m + j] * ref[j];
        }
        ref[i] = (b[i] - sum) / L[i * m + i];
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – reusable buffers                                            */
/* -------------------------------------------------------------------------- */
class ForwardSubstitutionAFTest : public ::testing::Test {
protected:
    // Buffers sized for the maximum dimension used in the suite
    float L_buf[MAX_M * MAX_M];
    float b_buf[MAX_M];
    float out_buf[MAX_M];
    float ref_buf[MAX_M];

    void SetUp() override {
        // Ensure deterministic randomness per test run
        std::srand(0);
    }

    // Utility to zero‑initialize output buffers before each run
    void clear_output() {
        std::memset(out_buf, 0, sizeof(out_buf));
        std::memset(ref_buf, 0, sizeof(ref_buf));
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests                                                       */
/* -------------------------------------------------------------------------- */
TEST_F(ForwardSubstitutionAFTest, InvalidInputs) {
    // size > 0, but one or more pointers are NULL
    EXPECT_EQ(qhblas_hvx_forward_substitution_af(nullptr, b_buf, out_buf, 10), -1);
    EXPECT_EQ(qhblas_hvx_forward_substitution_af(L_buf, nullptr, out_buf, 10), -1);
    EXPECT_EQ(qhblas_hvx_forward_substitution_af(L_buf, b_buf, nullptr, 10), -1);

    // size == 0 (any pointer combination should be rejected)
    EXPECT_EQ(qhblas_hvx_forward_substitution_af(nullptr, nullptr, nullptr, 0), -1);
    EXPECT_EQ(qhblas_hvx_forward_substitution_af(L_buf, b_buf, out_buf, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input tests (several matrix sizes)                                   */
/* -------------------------------------------------------------------------- */
TEST_F(ForwardSubstitutionAFTest, ValidInputsVariousSizes) {
    const uint32_t test_sizes[] = {1, 2, 10, 50, MAX_M};
    for (uint32_t m : test_sizes) {
        clear_output();
        // Prepare data for this size
        generate_input(m, L_buf, b_buf);
        generate_ref_output(m, L_buf, b_buf, ref_buf);


        // Execute the function under test
        int ret = qhblas_hvx_forward_substitution_af(L_buf, b_buf, out_buf, m);
        EXPECT_EQ(ret, 0) << "Function returned error for size " << m;

        // Verify each element against reference within tolerance
        for (uint32_t i = 0; i < m; ++i) {
            float diff = std::fabs(ref_buf[i] - out_buf[i]);
            EXPECT_LE(diff, TOLERANCE)
                << "Mismatch at index " << i << " for size " << m
                << " (ref=" << ref_buf[i] << ", out=" << out_buf[i] << ")";
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone test runner (optional)                                         */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
