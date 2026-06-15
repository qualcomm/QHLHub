#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_matrix_integrate_af.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_matrix_integrate_af with:
 *   - Positive cases (valid input matrices of various sizes)
 *   - Typical flow (random data, multiple m×n combinations)
 *   - Boundary checks (large dimensions, high epsilon tolerance)
 *
 * Original macros/logic and replacements:
 *   - create_input_data()   -> fill_random_input() helper (mirrors original)
 *   - create_output_data()  -> compute_reference_output() helper
 *   - Loops over marray/narray -> Parameterized TEST using ::testing::TestWithParam
 *   - Manual diff/epsilon   -> EXPECT_NEAR with the same epsilon (5000.0)
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <vector>
#include <tuple> // Added for std::tuple
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Helper functions (mirroring the original C helpers)                        */
/* -------------------------------------------------------------------------- */
static void fill_random_input(float *input, uint32_t m, uint32_t n)
{
    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            float sign = (std::rand() % 2 == 0) ? 1.0f : -1.0f;
            // shift right to reduce magnitude, similar to (rand()>>15)
            input[i * n + j] = sign * static_cast<float>(std::rand() % 128);
        }
    }
}

/* Compute the reference (CPU) result – identical to the original create_output_data */
static void compute_reference_output(const float *input, float *ref, uint32_t m, uint32_t n)
{
    float sum = 0.0f;
    for (uint32_t j = 0; j < n; ++j) {
        sum += input[j];
        ref[j] = sum;
    }

    for (uint32_t i = 1; i < m; ++i) {
        sum = 0.0f;
        for (uint32_t j = 0; j < n; ++j) {
            sum += input[i * n + j];
            ref[i * n + j] = sum + ref[(i - 1) * n + j];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Parameterized test fixture                                                  */
/* -------------------------------------------------------------------------- */
// CHANGED: std::pair -> std::tuple to match ::testing::Combine output
class MatrixIntegrateAFTest :
    public ::testing::TestWithParam<std::tuple<uint32_t, uint32_t>> {
protected:
    std::vector<float> input_;
    std::vector<float> output_hvx_;
    std::vector<float> reference_;
    const float epsilon_ = 5000.0f;   // tolerance used in the legacy test

    void SetUp() override {
        // CHANGED: GetParam().first -> std::get<0>(GetParam())
        uint32_t m = std::get<0>(GetParam());
        uint32_t n = std::get<1>(GetParam());
        size_t sz = static_cast<size_t>(m) * n;

        input_.resize(sz);
        output_hvx_.resize(sz);
        reference_.resize(sz);

        fill_random_input(input_.data(), m, n);
        compute_reference_output(input_.data(), reference_.data(), m, n);
    }

    void RunHVX(uint32_t m, uint32_t n) {
        // The function under test writes directly into output_hvx_
        qhblas_hvx_matrix_integrate_af(input_.data(),
                                       output_hvx_.data(),
                                       m, n);
    }
};

/* -------------------------------------------------------------------------- */
/* Test cases                                                                  */
/* -------------------------------------------------------------------------- */
TEST_P(MatrixIntegrateAFTest, MatchesReference)
{
    // CHANGED: GetParam().first -> std::get<0>(GetParam())
    uint32_t m = std::get<0>(GetParam());
    uint32_t n = std::get<1>(GetParam());

    RunHVX(m, n);

    const size_t total = static_cast<size_t>(m) * n;
    for (size_t idx = 0; idx < total; ++idx) {
        float diff = std::fabs(output_hvx_[idx] - reference_[idx]);
        EXPECT_LE(diff, epsilon_)
            << "Mismatch at index " << idx
            << " (m=" << m << ", n=" << n << "): "
            << "HVX=" << output_hvx_[idx]
            << ", Ref=" << reference_[idx];
    }
}

/* -------------------------------------------------------------------------- */
/* Instantiation of parameter set (mirrors original marray/narray)            */
/* -------------------------------------------------------------------------- */
static const uint32_t marray[5] = {10, 128, 512, 1024, 1920};
static const uint32_t narray[5] = {10, 200, 512, 780, 1440};

INSTANTIATE_TEST_SUITE_P(
    MatrixSizes,
    MatrixIntegrateAFTest,
    ::testing::Combine(
        ::testing::ValuesIn(marray),
        ::testing::ValuesIn(narray)),
    [](const ::testing::TestParamInfo<MatrixIntegrateAFTest::ParamType> &info) {
        // CHANGED: info.param.first -> std::get<0>(info.param)
        uint32_t m = std::get<0>(info.param);
        uint32_t n = std::get<1>(info.param);
        return "M" + std::to_string(m) + "_N" + std::to_string(n);
    });

/* -------------------------------------------------------------------------- */
/* Main entry point (optional – allows standalone execution)                  */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    // Seed the random generator to get reproducible runs if desired
    std::srand(0);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
