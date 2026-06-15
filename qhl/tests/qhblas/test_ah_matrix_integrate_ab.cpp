#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_ah_matrix_integrate_ab.c:
 * ------------------------------------------------------------
 * Original logic tested qhblas_hvx_ah_matrix_integrate_ab with:
 *   - Positive cases (valid input matrices of various sizes)
 *   - Typical flow (random data, multiple dimensions)
 *   - Boundary checks (smallest and largest supported dimensions)
 *
 * Original macros/logic and replacements:
 *   - create_input_data()   -> fill_random_input() helper
 *   - create_output_data()  -> compute_reference_output() helper
 *   - Loops over marray/narray -> Parameterized TEST_P with SizeParam
 *   - Manual malloc/free    -> std::vector allocation in fixture
 *   - Element‑wise comparison -> EXPECT_EQ inside a loop
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <vector>
#include <random>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Helper functions                                                            */
/* -------------------------------------------------------------------------- */

/* Fill matrix with pseudo‑random int8 values (both signs) */
static void fill_random_input(int8_t *data, uint32_t m, uint32_t n) {
    std::mt19937 rng(static_cast<unsigned>(std::random_device{}()));
    std::uniform_int_distribution<int32_t> sign_dist(0, 1);
    std::uniform_int_distribution<int32_t> val_dist(0, (1 << 20) - 1); // mimic rand()>>20

    for (uint32_t i = 0; i < m; ++i) {
        for (uint32_t j = 0; j < n; ++j) {
            int8_t sign = (sign_dist(rng) == 0) ? 1 : -1;
            data[i * n + j] = static_cast<int8_t>(sign * val_dist(rng));
        }
    }
}

/* Compute reference output (int16 cumulative sum across rows) */
static void compute_reference_output(const int8_t *in, int16_t *ref, uint32_t m, uint32_t n) {
    int16_t sum = 0;
    /* first row */
    for (uint32_t j = 0; j < n; ++j) {
        sum += static_cast<int16_t>(in[j]);
        ref[j] = sum;
    }
    /* remaining rows */
    for (uint32_t i = 1; i < m; ++i) {
        sum = 0;
        for (uint32_t j = 0; j < n; ++j) {
            sum += static_cast<int16_t>(in[i * n + j]);
            ref[i * n + j] = static_cast<int16_t>(sum + ref[(i - 1) * n + j]);
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Parameter structure for test sizes                                         */
/* -------------------------------------------------------------------------- */
struct SizeParam {
    uint32_t m;
    uint32_t n;
};

/* -------------------------------------------------------------------------- */
/* Test fixture – parameterized on matrix dimensions                          */
/* -------------------------------------------------------------------------- */
class MatrixIntegrateTest : public ::testing::TestWithParam<SizeParam> {
protected:
    std::vector<int8_t>  input_;
    std::vector<int16_t> output_hvx_;
    std::vector<int16_t> reference_;

    void SetUp() override {
        const SizeParam &p = GetParam();
        uint32_t total = p.m * p.n;
        input_.resize(total);
        output_hvx_.resize(total);
        reference_.resize(total);

        fill_random_input(input_.data(), p.m, p.n);
        compute_reference_output(input_.data(), reference_.data(), p.m, p.n);
    }
};

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the original successful test case)               */
/* -------------------------------------------------------------------------- */
TEST_P(MatrixIntegrateTest, ValidInput) {
    const SizeParam &p = GetParam();
    /* invoke the HVX implementation */
    qhblas_hvx_ah_matrix_integrate_ab(input_.data(),
                                      output_hvx_.data(),
                                      p.m, p.n);

    /* element‑wise verification against reference */
    const uint32_t total = p.m * p.n;
    for (uint32_t i = 0; i < total; ++i) {
        EXPECT_EQ(output_hvx_[i], reference_[i])
            << "Mismatch at index " << i
            << " (m=" << p.m << ", n=" << p.n << ")";
    }
}

/* -------------------------------------------------------------------------- */
/* Parameter instantiation – covers typical and boundary dimensions           */
/* -------------------------------------------------------------------------- */
INSTANTIATE_TEST_SUITE_P(
    MatrixSizes,
    MatrixIntegrateTest,
    ::testing::Values(
        SizeParam{10,   10},
        SizeParam{10,  200},
        SizeParam{10,  512},
        SizeParam{10,  780},
        SizeParam{10, 1440},
        SizeParam{128,  10},
        SizeParam{128, 200},
        SizeParam{128, 512},
        SizeParam{128, 780},
        SizeParam{128,1440},
        SizeParam{512,  10},
        SizeParam{512, 200},
        SizeParam{512, 512},
        SizeParam{512, 780},
        SizeParam{512,1440},
        SizeParam{1024, 10},
        SizeParam{1024,200},
        SizeParam{1024,512},
        SizeParam{1024,780},
        SizeParam{1024,1440},
        SizeParam{1920, 10},
        SizeParam{1920,200},
        SizeParam{1920,512},
        SizeParam{1920,780},
        SizeParam{1920,1440}
    ),
    [](const ::testing::TestParamInfo<SizeParam> &info) {
        return "M" + std::to_string(info.param.m) + "_N" + std::to_string(info.param.n);
    }
);

/* -------------------------------------------------------------------------- */
/* Entry point for standalone execution                                        */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
