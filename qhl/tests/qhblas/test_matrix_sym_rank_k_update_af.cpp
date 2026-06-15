#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for qhblas_hvx_matrix_sym_rank_k_update_af.c:
 * -------------------------------------------------------------------------
 * Original logic tested qhblas_hvx_matrix_sym_rank_k_update_af with:
 *   - Invalid inputs (NULL pointers, zero dimensions)
 *   - Positive cases (valid matrices)
 *   - Typical flow (random N, M values from two ranges)
 *   - Boundary checks (symmetry enforcement, tolerance 0.001f)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT32 / INIT_INPUT_FLOAT -> fill_random_range() helper
 *   - MAKE INPUT MATRIX SYMMETRIC          -> make_symmetric() helper
 *   - generate_ref_output (matmul)         -> generate_ref_output() helper
 *   - Loops over sizes                      -> Parameterized TEST_P over (N,M) pairs
 *   - Manual error counting                 -> EXPECT_NEAR / EXPECT_LT assertions
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <vector>
#include "qhblas_hvx.h"
#include "qhmath.h"

/* -------------------------------------------------------------------------- */
/* Helper data structures                                                    */
/* -------------------------------------------------------------------------- */

struct range_float_t {
    float lo;
    float hi;
};

static const range_float_t ranges0[] = {
    {-1.0f, -1.0f},
    {-0.001f, -0.0f},
    {0.0f, 0.001f},
    {0.001f, 1.0f}
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

struct range_uint32_t {
    uint32_t lo;
    uint32_t hi;
};

static const range_uint32_t vector_ranges[] = {
    {1,   100},
    {200, 400}
};

static const size_t RANGE_VECTOR = sizeof(vector_ranges) / sizeof(vector_ranges[0]);

static constexpr float TOLERANCE = 0.001f;

/* -------------------------------------------------------------------------- */
/* Random fill helpers (mirrors INIT_INPUT_FLOAT)                            */
/* -------------------------------------------------------------------------- */
static void fill_random_range(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_float_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Make a square matrix symmetric in‑place                                    */
/* -------------------------------------------------------------------------- */
static void make_symmetric(float *mtx, uint32_t N) {
    for (uint32_t i = 0; i < N; ++i) {
        for (uint32_t j = i; j < N; ++j) {
            mtx[i * N + j] = mtx[j * N + i];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Reference implementation (mirrors generate_ref_output)                    */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const float *A, const float *B,
                                float *ref, uint32_t N, uint32_t M) {
    // ref = A - (B * B^T)   where B is N x M
    // Compute B * B^T into temporary buffer
    std::vector<float> tmp(N * N, 0.0f);
    for (uint32_t i = 0; i < N; ++i) {
        for (uint32_t j = 0; j < N; ++j) {
            float sum = 0.0f;
            for (uint32_t k = 0; k < M; ++k) {
                sum += B[i * M + k] * B[j * M + k];
            }
            tmp[i * N + j] = sum;
        }
    }
    // ref = A - tmp
    for (uint32_t i = 0; i < N * N; ++i) {
        ref[i] = A[i] - tmp[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Parameterized test fixture for valid (N,M) pairs                           */
/* -------------------------------------------------------------------------- */
class MatrixSymRankKUpdateAFTest :
    public ::testing::TestWithParam<std::pair<uint32_t, uint32_t>> {
protected:
    std::vector<float> input_mtx1_;
    std::vector<float> input_mtx2_;
    std::vector<float> output_;
    std::vector<float> ref_output_;

    void SetUp() override {
        uint32_t N = GetParam().first;
        uint32_t M = GetParam().second;

        input_mtx1_.resize(N * N);
        input_mtx2_.resize(N * M);
        output_.resize(N * N);
        ref_output_.resize(N * N);

        // Fill matrices with random values in the defined ranges
        fill_random_range(input_mtx1_.data(), N * N);
        fill_random_range(input_mtx2_.data(), N * M);

        // Enforce symmetry on matrix 1
        make_symmetric(input_mtx1_.data(), N);

        // Compute reference result
        generate_ref_output(input_mtx1_.data(),
                            input_mtx2_.data(),
                            ref_output_.data(),
                            N, M);
    }
};

/* -------------------------------------------------------------------------- */
/* Generate test parameters (Cartesian product of the two vector ranges)    */
/* -------------------------------------------------------------------------- */
static std::vector<std::pair<uint32_t, uint32_t>> GenerateTestParams() {
    std::vector<std::pair<uint32_t, uint32_t>> params;
    for (size_t i = 0; i < RANGE_VECTOR; ++i) {
        uint32_t N = vector_ranges[i].lo + rand() % (vector_ranges[i].hi - vector_ranges[i].lo + 1);
        for (size_t j = 0; j < RANGE_VECTOR; ++j) {
            uint32_t M = vector_ranges[j].lo + rand() % (vector_ranges[j].hi - vector_ranges[j].lo + 1);
            params.emplace_back(N, M);
        }
    }
    return params;
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the original accuracy loop)                      */
/* -------------------------------------------------------------------------- */
TEST_P(MatrixSymRankKUpdateAFTest, Accuracy) {
    uint32_t N = GetParam().first;
    uint32_t M = GetParam().second;

    // Call the HVX implementation
    int ret = qhblas_hvx_matrix_sym_rank_k_update_af(
        input_mtx1_.data(),
        input_mtx2_.data(),
        output_.data(),
        N,
        M);

    EXPECT_EQ(ret, 0) << "Function should return 0 on success";

    // Verify each element against reference within tolerance
    for (size_t idx = 0; idx < static_cast<size_t>(N) * N; ++idx) {
        float diff = std::fabs(output_[idx] - ref_output_[idx]);
        EXPECT_LT(diff, TOLERANCE)
            << "Mismatch at index " << idx
            << " (N=" << N << ", M=" << M << "): "
            << "output=" << output_[idx] << ", ref=" << ref_output_[idx];
    }
}

/* Instantiate the parameterized suite */
INSTANTIATE_TEST_SUITE_P(
    ValidSizes,
    MatrixSymRankKUpdateAFTest,
    ::testing::ValuesIn(GenerateTestParams())
);

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (NULL pointers, zero dimensions)                       */
/* -------------------------------------------------------------------------- */
TEST(MatrixSymRankKUpdateAFInvalidTest, NullPointersOrZeroSize) {
    // Prepare a minimal valid buffer for the cases where only one pointer is null
    std::vector<float> dummy(16, 0.0f);

    // 1) All pointers NULL, non‑zero dimensions
    EXPECT_EQ(qhblas_hvx_matrix_sym_rank_k_update_af(nullptr, nullptr, nullptr, 4, 4), -1);

    // 2) input_mtx1 NULL
    EXPECT_EQ(qhblas_hvx_matrix_sym_rank_k_update_af(nullptr, dummy.data(), dummy.data(), 4, 4), -1);

    // 3) input_mtx2 NULL
    EXPECT_EQ(qhblas_hvx_matrix_sym_rank_k_update_af(dummy.data(), nullptr, dummy.data(), 4, 4), -1);

    // 4) output NULL
    EXPECT_EQ(qhblas_hvx_matrix_sym_rank_k_update_af(dummy.data(), dummy.data(), nullptr, 4, 4), -1);

    // 5) Zero dimensions (N == 0)
    EXPECT_EQ(qhblas_hvx_matrix_sym_rank_k_update_af(dummy.data(), dummy.data(), dummy.data(), 0, 4), -1);

    // 6) Zero dimensions (M == 0)
    EXPECT_EQ(qhblas_hvx_matrix_sym_rank_k_update_af(dummy.data(), dummy.data(), dummy.data(), 4, 0), 0);
}

/* -------------------------------------------------------------------------- */
/* Main entry point (optional – allows standalone execution)                  */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    // Seed random generator for reproducibility if desired
    srand(12345);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
