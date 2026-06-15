#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_f_vector_self_min_af.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_f_vector_self_min_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, valid output pointer)
 *   - Typical flow (random ranges)
 *   - Boundary checks (none specific beyond invalid/valid)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT          -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A1    -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_SCALAR_QFLOAT32-> Direct call + EXPECT_FLOAT_EQ on scalar result
 *   - generate_ref_output       -> generate_ref_min() helper (scalar min)
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhmath.h"
#include "qhblas_hvx.h"

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_float_t {
    float lo;
    float hi;
};

static const range_float_t ranges0[] = {
    { -1.0f,   -0.001f },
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
/* Reference generation (scalar min)                                          */
/* -------------------------------------------------------------------------- */
static float generate_ref_min(const float *in, uint32_t len) {
    if (len == 0) return 0.0f;  // undefined, but not used in valid test
    float min_val = in[0];
    for (uint32_t i = 1; i < len; ++i) {
        if (in[i] < min_val) min_val = in[i];
    }
    return min_val;
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorSelfMinAFTest : public ::testing::Test {
protected:
    float input_arr[ARR_LEN];
    float output;          // scalar output from the function
    float ref_min;         // reference minimum value

    void SetUp() override {
        // Initialise the whole array with random values in the defined ranges
        fill_random_range(input_arr, ARR_LEN);
        // Compute reference minimum for the whole buffer
        ref_min = generate_ref_min(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSelfMinAFTest, InvalidInputs) {
    // 1) valid input, null output pointer
    EXPECT_EQ(qhblas_hvx_f_vector_self_min_af(input_arr, nullptr, ARR_LEN), -1);

    // 2) null input, valid output pointer
    EXPECT_EQ(qhblas_hvx_f_vector_self_min_af(nullptr, &output, ARR_LEN), -1);

    // 3) null input, null output, length > 0
    EXPECT_EQ(qhblas_hvx_f_vector_self_min_af(nullptr, nullptr, ARR_LEN), -1);

    // 4) valid input, valid output, length == 0
    EXPECT_EQ(qhblas_hvx_f_vector_self_min_af(input_arr, &output, 0), -1);

    // 5) null input, null output, length == 0
    EXPECT_EQ(qhblas_hvx_f_vector_self_min_af(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSelfMinAFTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_f_vector_self_min_af(input_arr, &output, ARR_LEN), 0);

    // Verify the scalar output against the reference minimum
    const float tolerance = 1e-6f;   // reasonable tolerance for float min
    EXPECT_NEAR(output, ref_min, tolerance) << "Computed min differs from reference";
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
 * GoogleTest Migration Notes for test_vector_min_af.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_f_vector_self_min_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, valid output pointer)
 *   - Typical flow (randomized input values across several ranges)
 *   - Boundary checks (size = 0, null pointers)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT   -> InitInputFloat() helper in SetUp()
 *   - TEST_INVALID_INPUT_A1 -> Explicit EXPECT_EQ checks in InvalidInputs test
 *   - TEST_INPUT_SCALAR_FLOAT -> Explicit call + reference generation + EXPECT_FLOAT_EQ
 *   - generate_ref_output -> GenerateReferenceMin() static helper
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include "qhmath.h"
#include "qhblas.h"

static const size_t ARR_LEN = 128;   // same as the original test suite

struct RangeF { float lo; float hi; };
static const RangeF ranges0[] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

class VectorSelfMinAfTest : public ::testing::Test {
protected:
    float_a8_t input_arr[ARR_LEN];
    float     output;   // scalar result from the kernel

    // Fill `arr` with random floats spread over the defined ranges.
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

    // Reference implementation: minimum of the first `size` elements.
    static float GenerateReferenceMin(const float_a8_t* arr, uint32_t size) {
        float min_val = arr[0];
        for (uint32_t i = 0; i < size; ++i) {
            if (arr[i] < min_val) min_val = arr[i];
        }
        return min_val;
    }

    void SetUp() override {
        std::srand(12345);               // deterministic seed for reproducibility
        InitInputFloat(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests – mirrors TEST_INVALID_INPUT_A1 macro                 */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSelfMinAfTest, InvalidInputs) {
    // Helper lambda to avoid repetition
    auto call = [&](float_a8_t* in, float* out, uint32_t sz) {
        return qhblas_f_vector_self_min_af(in, out, sz);
    };

    // size = 0
    EXPECT_EQ(call(input_arr, &output, 0), -1);

    // output pointer null
    EXPECT_EQ(call(input_arr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(call(input_arr, nullptr, 0), -1);

    // input pointer null
    EXPECT_EQ(call(nullptr, &output, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr, &output, 0), -1);
    EXPECT_EQ(call(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr, nullptr, 0), -1);

    // Valid case – should succeed (return 0)
    EXPECT_EQ(call(input_arr, &output, static_cast<uint32_t>(ARR_LEN)), 0);
}

/* -------------------------------------------------------------------------- */
/* Accuracy test – mirrors TEST_INPUT_SCALAR_FLOAT macro                      */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSelfMinAfTest, AccuracyFullLength) {
    // Execute kernel
    ASSERT_EQ(qhblas_f_vector_self_min_af(input_arr, &output,
                                          static_cast<uint32_t>(ARR_LEN)), 0);

    // Compute reference result
    float ref = GenerateReferenceMin(input_arr,
                                     static_cast<uint32_t>(ARR_LEN));

    // Compare with a tight tolerance (float equality is acceptable here)
    EXPECT_FLOAT_EQ(output, ref);
}

/* -------------------------------------------------------------------------- */
/* Randomized reseed test – ensures robustness with different data patterns   */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSelfMinAfTest, RandomizedReseededAccuracy) {
    std::srand(54321);                 // different seed
    InitInputFloat(input_arr, ARR_LEN);

    ASSERT_EQ(qhblas_f_vector_self_min_af(input_arr, &output,
                                          static_cast<uint32_t>(ARR_LEN)), 0);

    float ref = GenerateReferenceMin(input_arr,
                                     static_cast<uint32_t>(ARR_LEN));
    EXPECT_FLOAT_EQ(output, ref);
}

/* -------------------------------------------------------------------------- */
/* Main entry point – required only when not linking against gtest_main      */
/* -------------------------------------------------------------------------- */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif
