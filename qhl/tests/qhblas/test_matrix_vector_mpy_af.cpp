#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_matrix_vector_mpy_af.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_matrix_vector_mpy_af with:
 *   - Positive cases (valid matrix and vector inputs)
 *   - Typical flow (matrix height varies from 1 to M)
 *   - Boundary checks (tolerance based comparison of each output element)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT          -> fill_random_range() helper
 *   - generate_ref_output       -> generate_ref_output() helper (identical logic)
 *   - Loop over matrix heights  -> single TEST that iterates over all heights
 *   - Manual error counting      -> EXPECT_NEAR assertions per element
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Constants matching the original test                                        */
/* -------------------------------------------------------------------------- */
static const uint32_t M = 100;          // maximum matrix height
static const uint32_t N = 100;          // matrix width (output length)
static const float    TOLERANCE = 0.001f;

/* -------------------------------------------------------------------------- */
/* Range definition used for random input generation                           */
/* -------------------------------------------------------------------------- */
struct range_float_t {
    float lo;
    float hi;
};

static const range_float_t ranges0[] = {
    { -1.0f,   -1.0f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper: fill an array with pseudo‑random values inside the defined ranges   */
/* -------------------------------------------------------------------------- */
static void fill_random_range(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_float_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference implementation – pure C version of the matrix‑vector multiply   */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const float *mat, const float *vec,
                                float *ref, uint32_t m_rows) {
    // Zero the reference buffer first
    std::memset(ref, 0, sizeof(float) * N);
    for (uint32_t col = 0; col < N; ++col) {
        for (uint32_t row = 0; row < m_rows; ++row) {
            ref[col] += mat[col * m_rows + row] * vec[row];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                        */
/* -------------------------------------------------------------------------- */
class MatrixVectorMpyAFTest : public ::testing::Test {
protected:
    // Buffers sized exactly as the original C test
    float input_mat[M * N];
    float input_vec[M];
    float output[N];
    float ref_output[N];

    void SetUp() override {
        // Initialise matrix and vector with random values in the prescribed ranges
        fill_random_range(input_mat, M * N);
        fill_random_range(input_vec, M);
    }
};

/* -------------------------------------------------------------------------- */
/* Core accuracy test – iterates over all supported matrix heights            */
/* -------------------------------------------------------------------------- */
TEST_F(MatrixVectorMpyAFTest, AccuracyAcrossHeights) {
    for (uint32_t height = 1; height <= M; ++height) {
        // Compute reference result for the current height
        generate_ref_output(input_mat, input_vec, ref_output, height);

        // Call the HVX implementation under test
        qhblas_hvx_matrix_vector_mpy_af(input_mat, input_vec, output, height, N);

        // Verify each output element against the reference within tolerance
        for (uint32_t i = 0; i < N; ++i) {
            EXPECT_NEAR(output[i], ref_output[i], TOLERANCE)
                << "Mismatch at column " << i << " for matrix height " << height;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone entry point (optional – enables direct execution)               */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    // Seed the pseudo‑random generator for reproducibility; can be changed if desired
    std::srand(0);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
