#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_matrix_integrate_aw.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_matrix_integrate_aw with:
 *   - Positive cases (valid input & output arrays)
 *   - Typical flow (multiple matrix sizes)
 *   - No explicit invalid‑input tests, but we add them for completeness
 *
 * Original macros/logic and replacements:
 *   - create_input_data()   -> fill_random_input() helper
 *   - create_output_data()  -> generate_reference_output() helper (mirrors reference algorithm)
 *   - Nested loops over m,n   -> Parameterized TEST_P with SizeParam
 *   - Manual malloc/free      -> std::vector<int32_t> buffers managed automatically
 *   - printf error reporting -> EXPECT_EQ/EXPECT_NE with detailed messages
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <vector>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Helper functions                                                            */
/* -------------------------------------------------------------------------- */

// Fill the input matrix with pseudo‑random signed 32‑bit values.
// The distribution loosely follows the original create_input_data().
static void fill_random_input(int32_t *data, uint32_t m, uint32_t n) {
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            int32_t sign = (std::rand() % 2 == 0) ? 1 : -1;
            // Shift right to reduce magnitude, similar to (rand()>>15)
            data[i * n + j] = sign * static_cast<int32_t>(std::rand() >> 15);
        }
    }
}

// Reference implementation of matrix integration (cumulative sum across rows).
// Mirrors the original create_output_data().
static void generate_reference_output(const int32_t *input,
                                      int32_t *ref,
                                      uint32_t m,
                                      uint32_t n) {
    // First row: prefix sum across columns
    int32_t sum = 0;
    for (uint32_t j = 0; j < n; ++j) {
        sum += input[j];
        ref[j] = sum;
    }

    // Remaining rows: cumulative sum of each row added to previous row's result
    for (uint32_t i = 1; i < m; ++i) {
        sum = 0;
        for (uint32_t j = 0; j < n; ++j) {
            sum += input[i * n + j];
            ref[i * n + j] = sum + ref[(i - 1) * n + j];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Parameter definition for size variations                                   */
/* -------------------------------------------------------------------------- */

struct SizeParam {
    uint32_t m;
    uint32_t n;
};

class MatrixIntegrateAWTest : public ::testing::TestWithParam<SizeParam> {
protected:
    std::vector<int32_t> input_;
    std::vector<int32_t> output_hvx_;
    std::vector<int32_t> reference_;

    void SetUp() override {
        const SizeParam &p = GetParam();
        input_.resize(p.m * p.n);
        output_hvx_.resize(p.m * p.n);
        reference_.resize(p.m * p.n);

        fill_random_input(input_.data(), p.m, p.n);
        generate_reference_output(input_.data(), reference_.data(), p.m, p.n);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (added for robustness)                                 */
/* -------------------------------------------------------------------------- */

TEST(MatrixIntegrateAWInvalid, NullInput) {
    // m and n are non‑zero but input pointer is nullptr
    EXPECT_EQ(qhblas_hvx_matrix_integrate_aw(nullptr, nullptr, 10, 10), -1);
}

TEST(MatrixIntegrateAWInvalid, NullOutput) {
    // Valid input, but output pointer is nullptr
    std::vector<int32_t> dummy(10 * 10);
    fill_random_input(dummy.data(), 10, 10);
    EXPECT_EQ(qhblas_hvx_matrix_integrate_aw(dummy.data(), nullptr, 10, 10), -1);
}

TEST(MatrixIntegrateAWInvalid, ZeroDimensions) {
    // Zero rows
    std::vector<int32_t> dummy(1);
    EXPECT_EQ(qhblas_hvx_matrix_integrate_aw(dummy.data(), dummy.data(), 0, 10), -1);
    // Zero columns
    EXPECT_EQ(qhblas_hvx_matrix_integrate_aw(dummy.data(), dummy.data(), 10, 0), -1);
    // Both zero
    EXPECT_EQ(qhblas_hvx_matrix_integrate_aw(dummy.data(), dummy.data(), 0, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input tests (parameterized over several matrix sizes)                */
/* -------------------------------------------------------------------------- */

INSTANTIATE_TEST_SUITE_P(
    SizeVariants,
    MatrixIntegrateAWTest,
    ::testing::Values(
        SizeParam{10,   10},
        SizeParam{128,  200},
        SizeParam{512,  512},
        SizeParam{1024, 780},
        SizeParam{1920,1440}
    ),
    [](const ::testing::TestParamInfo<MatrixIntegrateAWTest::ParamType> &info) {
        return "M" + std::to_string(info.param.m) + "_N" + std::to_string(info.param.n);
    });

TEST_P(MatrixIntegrateAWTest, MatchesReference) {
    const SizeParam &p = GetParam();

    // Execute the HVX implementation
    int32_t ret = qhblas_hvx_matrix_integrate_aw(input_.data(),
                                                output_hvx_.data(),
                                                p.m,
                                                p.n);
    EXPECT_EQ(ret, 0) << "Function returned error for size m=" << p.m << " n=" << p.n;

    // Element‑wise comparison with the reference result
    for (uint32_t i = 0; i < p.m; ++i) {
        for (uint32_t j = 0; j < p.n; ++j) {
            uint32_t idx = i * p.n + j;
            EXPECT_EQ(output_hvx_[idx], reference_[idx])
                << "Mismatch at (i=" << i << ", j=" << j << ") "
                << "expected " << reference_[idx] << " got " << output_hvx_[idx];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point (optional – allows standalone execution)                  */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
