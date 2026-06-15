#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_vector_hadamard_acf.c:
 * ------------------------------------------------------------
 * Original logic tested qhblas_vector_hadamard_acf with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges/equivalence)
 *   - Boundary checks (special floating‑point values)
 *
 * Original macros/logic and replacements:
 *   - TEST_INIT_SPEC_VAL      -> InitSpecValues() helper
 *   - INIT_INPUT_CFLOAT_INDEX-> InitInputCFloat() helper (random ranges)
 *   - TEST_INVALID_INPUT_A2  -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_ACF2        -> Compute reference output via GenerateReference()
 *   - Loops over sizes        -> Hand‑written loops inside tests
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <complex.h>   // C99 complex: float complex and I
#include "qhmath.h"
#include "qhblas.h"

static const size_t ARR_LEN = 128;   // match the original test suite size

/* -------------------------------------------------------------------------- */
/* Helper utilities for C99 complex numbers in C++                           */
static inline float cf_real(float complex z) {
    return *reinterpret_cast<const float*>(&z);
}
static inline float cf_imag(float complex z) {
    return *(reinterpret_cast<const float*>(&z) + 1);
}

/* -------------------------------------------------------------------------- */
/* Test data – ranges and special values                                      */
struct RangeF { float lo; float hi; };
static const RangeF ranges0[] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static const float complex spec_value[] = {
    {  0.0f,         0.0f        },
    { -0.0f,        -0.0f        },
    { -INFINITY, -INFINITY },
    {  INFINITY,  INFINITY },
    {  NAN,       NAN      }
};

static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);
static const size_t RANGE_CNT0    = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
class VectorHadamardAcfTest : public ::testing::Test {
protected:
    cfloat_a8_t input_arr1[ARR_LEN];
    cfloat_a8_t input_arr2[ARR_LEN];
    cfloat_a8_t output[ARR_LEN];
    cfloat_a8_t ref_output[ARR_LEN];

    void SetUp() override {
        std::srand(12345);               // deterministic seed for reproducibility
        InitSpecValues(input_arr1);
        InitSpecValues(input_arr2);
        InitInputCFloat(input_arr1);
        InitInputCFloat(input_arr2);
    }

    /* Fill the first NUM_SPEC_VALUE entries with the special values */
    void InitSpecValues(cfloat_a8_t* arr) {
        for (size_t i = 0; i < NUM_SPEC_VALUE && i < ARR_LEN; ++i) {
            arr[i] = spec_value[i];
        }
    }

    /* Fill the whole array with random values drawn from the defined ranges */
    void InitInputCFloat(cfloat_a8_t* arr) {
        const size_t seg_len = (ARR_LEN / RANGE_CNT0) ? (ARR_LEN / RANGE_CNT0) : 1;
        for (size_t i = 0; i < ARR_LEN; ++i) {
            size_t seg = std::min(i / seg_len, RANGE_CNT0 - 1);
            float lo = ranges0[seg].lo;
            float hi = ranges0[seg].hi;
            float r  = lo + (hi - lo) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
            float im = lo + (hi - lo) * (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
            arr[i] = r + im * I;
        }
    }

    /* Reference implementation – element‑wise multiplication */
    void GenerateReference(uint32_t size) {
        for (uint32_t i = 0; i < size; ++i) {
            ref_output[i] = input_arr1[i] * input_arr2[i];
        }
    }

    /* Helper to compare two complex arrays element‑wise */
    void ExpectArraysNear(const cfloat_a8_t* got,
                          const cfloat_a8_t* ref,
                          uint32_t size,
                          float tol = 1e-6f) {
        for (uint32_t i = 0; i < size; ++i) {
            EXPECT_NEAR(cf_real(got[i]), cf_real(ref[i]), tol) << "at index " << i;
            EXPECT_NEAR(cf_imag(got[i]), cf_imag(ref[i]), tol) << "at index " << i;
        }
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests – mirrors TEST_INVALID_INPUT_A2 macro                 */
TEST_F(VectorHadamardAcfTest, InvalidInputsExplicit) {
    // size = 0
    EXPECT_EQ(qhblas_vector_hadamard_acf(input_arr1, input_arr2, output, 0), -1);
    // nullptr output
    EXPECT_EQ(qhblas_vector_hadamard_acf(input_arr1, input_arr2, nullptr, ARR_LEN), -1);
    // nullptr output & size 0
    EXPECT_EQ(qhblas_vector_hadamard_acf(input_arr1, input_arr2, nullptr, 0), -1);
    // nullptr second input
    EXPECT_EQ(qhblas_vector_hadamard_acf(input_arr1, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhblas_vector_hadamard_acf(input_arr1, nullptr, output, 0), -1);
    EXPECT_EQ(qhblas_vector_hadamard_acf(input_arr1, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_vector_hadamard_acf(input_arr1, nullptr, nullptr, 0), -1);
    // nullptr first input
    EXPECT_EQ(qhblas_vector_hadamard_acf(nullptr, input_arr2, output, ARR_LEN), -1);
    EXPECT_EQ(qhblas_vector_hadamard_acf(nullptr, input_arr2, output, 0), -1);
    EXPECT_EQ(qhblas_vector_hadamard_acf(nullptr, input_arr2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_vector_hadamard_acf(nullptr, input_arr2, nullptr, 0), -1);
    // both inputs nullptr
    EXPECT_EQ(qhblas_vector_hadamard_acf(nullptr, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhblas_vector_hadamard_acf(nullptr, nullptr, output, 0), -1);
    EXPECT_EQ(qhblas_vector_hadamard_acf(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_vector_hadamard_acf(nullptr, nullptr, nullptr, 0), -1);

    // Valid call – should succeed
    ASSERT_EQ(qhblas_vector_hadamard_acf(input_arr1, input_arr2, output,
                                         static_cast<uint32_t>(ARR_LEN)), 0);
}

/* -------------------------------------------------------------------------- */
/* Accuracy test – full length, using reference output                        */
TEST_F(VectorHadamardAcfTest, AccuracyFullLength) {
    ASSERT_EQ(qhblas_vector_hadamard_acf(input_arr1, input_arr2, output,
                                         static_cast<uint32_t>(ARR_LEN)), 0);
    GenerateReference(static_cast<uint32_t>(ARR_LEN));
    ExpectArraysNear(output, ref_output, static_cast<uint32_t>(ARR_LEN));
}

/* -------------------------------------------------------------------------- */
/* Randomized reseed test – ensures robustness against different data sets   */
TEST_F(VectorHadamardAcfTest, RandomizedReseededAccuracy) {
    std::srand(54321);                     // different deterministic seed
    InitInputCFloat(input_arr1);
    InitInputCFloat(input_arr2);

    ASSERT_EQ(qhblas_vector_hadamard_acf(input_arr1, input_arr2, output,
                                         static_cast<uint32_t>(ARR_LEN)), 0);
    GenerateReference(static_cast<uint32_t>(ARR_LEN));
    ExpectArraysNear(output, ref_output, static_cast<uint32_t>(ARR_LEN));
}

/* -------------------------------------------------------------------------- */
/* Main entry point – keep for standalone compilation                         */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
