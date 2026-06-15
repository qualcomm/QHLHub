#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_vector_dot_acf.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_cf_vector_dot_acf with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid arrays, full length)
 *   - Typical flow (randomized input generation)
 *   - Boundary checks (size = 0, null output pointer)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_CFLOAT -> replaced by InitInputCFloat() helper in SetUp()
 *   - TEST_INVALID_INPUT_A2 -> replaced by explicit EXPECT_EQ checks in InvalidInputsExplicit
 *   - TEST_INPUT_SCALAR_CFLOAT -> replaced by AccuracyFullLength test using ASSERT/EXPECT_NEAR
 *   - generate_ref_output -> replaced by static GenerateReferenceDot()
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <complex.h>   // C99 complex types
#include "qhmath.h"
#include "qhblas.h"
//#include "qhblas_test.h"   // provides ARR_LEN and other test utilities

static const size_t ARR_LEN = 128;
// Helper to extract real/imag parts from a C99 float complex in C++
static inline float cf_real(float complex z) {
    return *reinterpret_cast<const float*>(&z);
}
static inline float cf_imag(float complex z) {
    return *(reinterpret_cast<const float*>(&z) + 1);
}

// Range definition used by the original INIT_INPUT_CFLOAT macro
struct RangeF { float lo; float hi; };
static const RangeF ranges0[] = {
    { -0.1f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  0.1f   }
};

class CfVectorDotAcfTest : public ::testing::Test {
protected:
    cfloat_a8_t input_arr1[ARR_LEN];
    cfloat_a8_t input_arr2[ARR_LEN];

    // Replicates the behaviour of INIT_INPUT_CFLOAT from the legacy test
    void InitInputCFloat(cfloat_a8_t* arr, size_t len) {
        const size_t seg_cnt = sizeof(ranges0) / sizeof(ranges0[0]);
        const size_t seg_len = (len / seg_cnt) ? (len / seg_cnt) : 1;
        for (size_t i = 0; i < len; ++i) {
            size_t seg = std::min(i / seg_len, seg_cnt - 1);
            float lo = ranges0[seg].lo;
            float hi = ranges0[seg].hi;
            float rand_factor = static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
            float re = lo + (hi - lo) * rand_factor;
            float im = lo + (hi - lo) * rand_factor;
            arr[i] = re + im * I;
        }
    }

    // Reference implementation used for accuracy comparison
    static float complex GenerateReferenceDot(const cfloat_a8_t* a,
                                              const cfloat_a8_t* b,
                                              uint32_t size) {
        float complex acc = 0.0f + 0.0f * I;
        for (uint32_t i = 0; i < size; ++i) {
            acc += a[i] * b[i];
        }
        return acc;
    }

    void SetUp() override {
        std::srand(12345);               // deterministic seed for reproducibility
        InitInputCFloat(input_arr1, ARR_LEN);
        InitInputCFloat(input_arr2, ARR_LEN);
    }
};

// ---------------------------------------------------------------------------
// Invalid input handling – mirrors TEST_INVALID_INPUT_A2 macro
// ---------------------------------------------------------------------------
TEST_F(CfVectorDotAcfTest, InvalidInputsExplicit) {
    float complex out_scalar = 0.0f + 0.0f * I;

    // size = 0
    EXPECT_EQ(qhblas_cf_vector_dot_acf(input_arr1, input_arr2, &out_scalar, 0), -1);
    // null output pointer
    EXPECT_EQ(qhblas_cf_vector_dot_acf(input_arr1, input_arr2, nullptr, ARR_LEN), -1);
    // both size zero and null output
    EXPECT_EQ(qhblas_cf_vector_dot_acf(input_arr1, input_arr2, nullptr, 0), -1);
    // first vector null
    EXPECT_EQ(qhblas_cf_vector_dot_acf(nullptr, input_arr2, &out_scalar, ARR_LEN), -1);
    EXPECT_EQ(qhblas_cf_vector_dot_acf(nullptr, input_arr2, &out_scalar, 0), -1);
    EXPECT_EQ(qhblas_cf_vector_dot_acf(nullptr, input_arr2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_cf_vector_dot_acf(nullptr, input_arr2, nullptr, 0), -1);
    // second vector null
    EXPECT_EQ(qhblas_cf_vector_dot_acf(input_arr1, nullptr, &out_scalar, ARR_LEN), -1);
    EXPECT_EQ(qhblas_cf_vector_dot_acf(input_arr1, nullptr, &out_scalar, 0), -1);
    EXPECT_EQ(qhblas_cf_vector_dot_acf(input_arr1, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_cf_vector_dot_acf(input_arr1, nullptr, nullptr, 0), -1);
    // both vectors null
    EXPECT_EQ(qhblas_cf_vector_dot_acf(nullptr, nullptr, &out_scalar, ARR_LEN), -1);
    EXPECT_EQ(qhblas_cf_vector_dot_acf(nullptr, nullptr, &out_scalar, 0), -1);
    EXPECT_EQ(qhblas_cf_vector_dot_acf(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_cf_vector_dot_acf(nullptr, nullptr, nullptr, 0), -1);

    // Valid case – ensure the function succeeds and matches reference
    out_scalar = 0.0f + 0.0f * I;
    ASSERT_EQ(qhblas_cf_vector_dot_acf(input_arr1, input_arr2, &out_scalar,
                                      static_cast<uint32_t>(ARR_LEN)), 0);
    float complex ref = GenerateReferenceDot(input_arr1, input_arr2,
                                             static_cast<uint32_t>(ARR_LEN));
    EXPECT_NEAR(cf_real(out_scalar), cf_real(ref), 1e-6f);
    EXPECT_NEAR(cf_imag(out_scalar), cf_imag(ref), 1e-6f);
}

// ---------------------------------------------------------------------------
// Accuracy test for a full‑length vector – mirrors TEST_INPUT_SCALAR_CFLOAT
// ---------------------------------------------------------------------------
TEST_F(CfVectorDotAcfTest, AccuracyFullLength) {
    float complex out = 0.0f + 0.0f * I;
    ASSERT_EQ(qhblas_cf_vector_dot_acf(input_arr1, input_arr2, &out,
                                      static_cast<uint32_t>(ARR_LEN)), 0);
    float complex ref = GenerateReferenceDot(input_arr1, input_arr2,
                                             static_cast<uint32_t>(ARR_LEN));
    EXPECT_NEAR(cf_real(out), cf_real(ref), 1e-6f);
    EXPECT_NEAR(cf_imag(out), cf_imag(ref), 1e-6f);
}

// ---------------------------------------------------------------------------
// Optional: randomized reseed to exercise typical flow with different data
// ---------------------------------------------------------------------------
TEST_F(CfVectorDotAcfTest, RandomizedReseededAccuracy) {
    std::srand(54321);                     // different deterministic seed
    InitInputCFloat(input_arr1, ARR_LEN);
    InitInputCFloat(input_arr2, ARR_LEN);

    float complex out = 0.0f + 0.0f * I;
    ASSERT_EQ(qhblas_cf_vector_dot_acf(input_arr1, input_arr2, &out,
                                      static_cast<uint32_t>(ARR_LEN)), 0);
    float complex ref = GenerateReferenceDot(input_arr1, input_arr2,
                                             static_cast<uint32_t>(ARR_LEN));
    EXPECT_NEAR(cf_real(out), cf_real(ref), 1e-6f);
    EXPECT_NEAR(cf_imag(out), cf_imag(ref), 1e-6f);
}

// ---------------------------------------------------------------------------
// Main entry point – required only when not linking against gtest_main
// ---------------------------------------------------------------------------
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
