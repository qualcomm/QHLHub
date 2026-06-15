#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_aw_matrix_integrate_ah.c:
 * -----------------------------------------------------------
 * Original logic tested qhblas_hvx_aw_matrix_integrate_ah with:
 *   - Invalid inputs (NULL pointers, zero dimensions)
 *   - Positive cases (valid random matrices)
 *   - Typical flow (multiple matrix sizes)
 *   - Boundary checks (different m/n combinations)
 *
 * Original macros/logic and replacements:
 *   - create_input_data()   -> fill_random_input() helper (C++ std::vector)
 *   - create_output_data()  -> generate_reference_output() helper (same algorithm)
 *   - Loops over size arrays -> single TEST_F that iterates over the same arrays
 *   - Manual pass/fail counters -> EXPECT_EQ / EXPECT_NE for each element
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <vector>
#include <algorithm>
#include "qhblas_hvx.h"
#include "qhmath.h"

/* -------------------------------------------------------------------------- */
/* Helper functions mirroring the original C helpers                           */
/* -------------------------------------------------------------------------- */

// Fill matrix with pseudo‑random signed 16‑bit values (same distribution as original)
static void fill_random_input(std::vector<int16_t> &mat, uint32_t m, uint32_t n) {
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            int16_t sign = (std::rand() % 2 == 0) ? 1 : -1;
            mat[i * n + j] = static_cast<int16_t>(sign * (std::rand() >> 20));
        }
    }
}

// Reference implementation of the matrix‑integrate operation (identical to create_output_data)
static void generate_reference_output(const std::vector<int16_t> &input,
                                      std::vector<int32_t> &ref,
                                      uint32_t m, uint32_t n) {
    int32_t sum = 0;
    // first row
    for (uint32_t j = 0; j < n; ++j) {
        sum += static_cast<int32_t>(input[j]);
        ref[j] = sum;
    }
    // remaining rows
    for (uint32_t i = 1; i < m; ++i) {
        sum = 0;
        for (uint32_t j = 0; j < n; ++j) {
            sum += static_cast<int32_t>(input[i * n + j]);
            ref[i * n + j] = sum + ref[(i - 1) * n + j];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – reusable buffers and size tables                           */
/* -------------------------------------------------------------------------- */

class MatrixIntegrateAHTest : public ::testing::Test {
protected:
    // Size tables taken from the original test
    const std::vector<uint32_t> m_vals = {10, 128, 512, 1024, 1920};
    const std::vector<uint32_t> n_vals = {10, 200, 512, 780, 1440};

    // Helper to run a single (m,n) case and perform element‑wise verification
    void RunValidCase(uint32_t m, uint32_t n) {
        std::vector<int16_t> input(m * n);
        std::vector<int32_t> output_hvx(m * n);
        std::vector<int32_t> reference(m * n);

        fill_random_input(input, m, n);
        generate_reference_output(input, reference, m, n);

        // Call the function under test
        int32_t ret = qhblas_hvx_aw_matrix_integrate_ah(input.data(),
                                                        output_hvx.data(),
                                                        m, n);
        EXPECT_EQ(ret, 0) << "Function returned error for m=" << m << " n=" << n;

        // Verify each element
        for (size_t idx = 0; idx < static_cast<size_t>(m) * n; ++idx) {
            EXPECT_EQ(output_hvx[idx], reference[idx])
                << "Mismatch at index " << idx << " (m=" << m << " n=" << n << ")";
        }
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests                                                       */
/* -------------------------------------------------------------------------- */

TEST_F(MatrixIntegrateAHTest, InvalidInputs) {
    // Prepare a minimal valid buffer for non‑null pointer cases
    const uint32_t m = 1, n = 1;
    std::vector<int16_t> dummy_input(m * n);
    std::vector<int32_t> dummy_output(m * n);
    fill_random_input(dummy_input, m, n);

    // 1) input pointer NULL
    EXPECT_NE(qhblas_hvx_aw_matrix_integrate_ah(nullptr,
                                                dummy_output.data(),
                                                m, n), 0);

    // 2) output pointer NULL
    EXPECT_NE(qhblas_hvx_aw_matrix_integrate_ah(dummy_input.data(),
                                                nullptr,
                                                m, n), 0);

    // 3) both pointers NULL
    EXPECT_NE(qhblas_hvx_aw_matrix_integrate_ah(nullptr,
                                                nullptr,
                                                m, n), 0);

    // 4) zero dimensions with valid pointers
    EXPECT_NE(qhblas_hvx_aw_matrix_integrate_ah(dummy_input.data(),
                                                dummy_output.data(),
                                                0, n), 0);
    EXPECT_NE(qhblas_hvx_aw_matrix_integrate_ah(dummy_input.data(),
                                                dummy_output.data(),
                                                m, 0), 0);
    EXPECT_NE(qhblas_hvx_aw_matrix_integrate_ah(dummy_input.data(),
                                                dummy_output.data(),
                                                0, 0), 0);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input tests across the original size matrix combinations            */
/* -------------------------------------------------------------------------- */

TEST_F(MatrixIntegrateAHTest, ValidSizes) {
    for (uint32_t m : m_vals) {
        for (uint32_t n : n_vals) {
            RunValidCase(m, n);
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone test runner                                                   */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
