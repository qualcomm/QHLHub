#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_f_vector_dot_af.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_hvx_f_vector_dot_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid arrays, expected dot product)
 *   - Typical flow (random ranges for inputs)
 *   - Boundary checks (length zero, null pointers)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT          -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A2    -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_SCALAR_QFLOAT32-> Explicit call, EXPECT_EQ for return, then
 *                                 element‑wise EXPECT_NEAR against reference output
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhblas_hvx.h"

#ifndef ARR_LEN
#define ARR_LEN 1024   // fallback if not defined elsewhere
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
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
/* Random fill helper (mirrors INIT_INPUT_FLOAT)                             */
/* -------------------------------------------------------------------------- */
static void fill_random_range(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_float_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (dot product)                                         */
/* -------------------------------------------------------------------------- */
static float generate_ref_output(const float *a, const float *b, uint32_t len) {
    float ref = 0.0f;
    for (uint32_t i = 0; i < len; ++i) {
        ref += a[i] * b[i];
    }
    return ref;
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorDotAFTest : public ::testing::Test {
protected:
    float input_arr1[ARR_LEN];
    float input_arr2[ARR_LEN];
    float output;          // scalar output from the HVX routine
    float ref_output;      // reference scalar result

    void SetUp() override {
        // Initialise both input arrays with random values in the defined ranges
        fill_random_range(input_arr1, ARR_LEN);
        fill_random_range(input_arr2, ARR_LEN);
        // Compute reference dot‑product
        ref_output = generate_ref_output(input_arr1, input_arr2, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorDotAFTest, InvalidInputs) {
    // 1) output pointer NULL
    EXPECT_EQ(qhblas_hvx_f_vector_dot_af(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 2) length == 0 (both inputs valid, output valid)
    EXPECT_EQ(qhblas_hvx_f_vector_dot_af(input_arr1, input_arr2, &output, 0), -1);

    // 3) first input NULL
    EXPECT_EQ(qhblas_hvx_f_vector_dot_af(nullptr, input_arr2, &output, ARR_LEN), -1);

    // 4) second input NULL
    EXPECT_EQ(qhblas_hvx_f_vector_dot_af(input_arr1, nullptr, &output, ARR_LEN), -1);

    // 5) both inputs NULL, length > 0, output valid
    EXPECT_EQ(qhblas_hvx_f_vector_dot_af(nullptr, nullptr, &output, ARR_LEN), -1);

    // 6) both inputs NULL, length > 0, output NULL
    EXPECT_EQ(qhblas_hvx_f_vector_dot_af(nullptr, nullptr, nullptr, ARR_LEN), -1);

    // 7) both inputs NULL, length == 0, output valid
    EXPECT_EQ(qhblas_hvx_f_vector_dot_af(nullptr, nullptr, &output, 0), -1);

    // 8) both inputs NULL, length == 0, output NULL
    EXPECT_EQ(qhblas_hvx_f_vector_dot_af(nullptr, nullptr,nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorDotAFTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_f_vector_dot_af(input_arr1, input_arr2, &output, ARR_LEN), 0);

    // Verify the scalar result against the reference with a tolerance
    const float tolerance = 1e-5f* ARR_LEN;
    EXPECT_NEAR(output, ref_output, tolerance) << "Dot‑product mismatch";
}

/* -------------------------------------------------------------------------- */
/* Entry point for standalone execution                                        */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
/**
 * GoogleTest Migration Notes for test_vector_dot_af.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_f_vector_dot_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges/equivalence)
 *   - Boundary checks
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT   -> InitInputFloat() helper called in SetUp()
 *   - TEST_INVALID_INPUT_A2 -> Expanded into explicit EXPECT_EQ checks
 *   - TEST_INPUT_SCALAR_FLOAT -> Expanded into a full accuracy test using GenerateReferenceDot()
 *   - generate_ref_output -> GenerateReferenceDot() static method
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include "qhmath.h"
#include "qhblas.h"

static const size_t ARR_LEN = 128;   // match the original test configuration

struct RangeF { float lo; float hi; };
static const RangeF ranges0[] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

class VectorDotAfTest : public ::testing::Test {
protected:
    float_a8_t input_arr1[ARR_LEN];
    float_a8_t input_arr2[ARR_LEN];

    void SetUp() override {
        std::srand(12345);               // deterministic seed for reproducibility
        InitInputFloat(input_arr1, ARR_LEN);
        InitInputFloat(input_arr2, ARR_LEN);
    }

    // Replicates the behaviour of INIT_INPUT_FLOAT macro used in the legacy test.
    void InitInputFloat(float_a8_t* arr, size_t len) {
        const size_t seg_cnt = sizeof(ranges0) / sizeof(ranges0[0]);
        const size_t seg_len = (len / seg_cnt) ? (len / seg_cnt) : 1;
        for (size_t i = 0; i < len; ++i) {
            size_t seg = std::min(i / seg_len, seg_cnt - 1);
            float lo = ranges0[seg].lo;
            float hi = ranges0[seg].hi;
            float rnd = lo + (hi - lo) *
                (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
            arr[i] = rnd;
        }
    }

    // Reference dot‑product used for accuracy comparison.
    static float GenerateReferenceDot(const float_a8_t* a,
                                      const float_a8_t* b,
                                      uint32_t size) {
        float acc = 0.0f;
        for (uint32_t i = 0; i < size; ++i) {
            acc += a[i] * b[i];
        }
        return acc;
    }
};

TEST_F(VectorDotAfTest, InvalidInputsExplicit) {
    float out_scalar = 0.0f;

    // All combinations that should return -1 (error)
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, input_arr2, &out_scalar, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, input_arr2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, input_arr2, nullptr, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, nullptr, &out_scalar, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, nullptr, &out_scalar, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, nullptr, nullptr, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, input_arr2, &out_scalar, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, input_arr2, &out_scalar, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, input_arr2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, input_arr2, nullptr, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, nullptr, &out_scalar, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, nullptr, &out_scalar, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, nullptr, nullptr, 0), -1);

    // Valid case – should succeed and produce correct dot product
    out_scalar = 0.0f;
    ASSERT_EQ(qhblas_f_vector_dot_af(input_arr1, input_arr2, &out_scalar,
                                    static_cast<uint32_t>(ARR_LEN)), 0);
    float ref = GenerateReferenceDot(input_arr1, input_arr2,
                                    static_cast<uint32_t>(ARR_LEN));
    EXPECT_NEAR(out_scalar, ref, 1e-6f);
}

TEST_F(VectorDotAfTest, AccuracyFullLength) {
    float out = 0.0f;
    ASSERT_EQ(qhblas_f_vector_dot_af(input_arr1, input_arr2, &out,
                                    static_cast<uint32_t>(ARR_LEN)), 0);
    float ref = GenerateReferenceDot(input_arr1, input_arr2,
                                    static_cast<uint32_t>(ARR_LEN));
    EXPECT_NEAR(out, ref, 1e-6f);
}

TEST_F(VectorDotAfTest, RandomizedReseededAccuracy) {
    std::srand(54321);                     // different seed to vary data
    InitInputFloat(input_arr1, ARR_LEN);
    InitInputFloat(input_arr2, ARR_LEN);

    float out = 0.0f;
    ASSERT_EQ(qhblas_f_vector_dot_af(input_arr1, input_arr2, &out,
                                    static_cast<uint32_t>(ARR_LEN)), 0);
    float ref = GenerateReferenceDot(input_arr1, input_arr2,
                                    static_cast<uint32_t>(ARR_LEN));
    EXPECT_NEAR(out, ref, 1e-6f);
}

// If linking without gtest_main, provide a main entry point.
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif
