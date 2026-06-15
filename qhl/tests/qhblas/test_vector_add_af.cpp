#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_add_af.c:
 * ---------------------------------------------------
 * Original logic tested qhblas_hvx_vector_add_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (array length edge cases)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT               -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A2          -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_QFLOAT32_A2_T       -> generate_ref_output() + tolerance‑based EXPECT_NEAR checks
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhblas_hvx.h"

#ifndef ARR_LEN
#define ARR_LEN 1024          // fallback if not defined elsewhere
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_float_t {
    float lo;
    float hi;
};

static const range_float_t ranges0[] = {
    { -1000.0f, -100.0f },
    { -100.0f,   100.0f },
    {  100.0f,  1000.0f }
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
/* Reference generation (mirrors element‑wise addition)                       */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const float *a, const float *b, float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = a[i] + b[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorAddAFTest : public ::testing::Test {
protected:
    float input_arr1[ARR_LEN];
    float input_arr2[ARR_LEN];
    float output[ARR_LEN];
    float ref_output[ARR_LEN];

    void SetUp() override {
        // Initialise both input arrays with random values in the defined ranges
        fill_random_range(input_arr1, ARR_LEN);
        fill_random_range(input_arr2, ARR_LEN);
        // Compute reference output for the whole buffer
        generate_ref_output(input_arr1, input_arr2, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorAddAFTest, InvalidInputs) {
    // 1) length == 0, valid pointers
    EXPECT_EQ(qhblas_hvx_vector_add_af(input_arr1, input_arr2, output, 0), -1);

    // 2) output NULL, valid inputs, non‑zero length
    EXPECT_EQ(qhblas_hvx_vector_add_af(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 3) length == 0, output NULL
    EXPECT_EQ(qhblas_hvx_vector_add_af(input_arr1, input_arr2, nullptr, 0), -1);

    // 4) input_arr2 NULL, valid input_arr1 and output
    EXPECT_EQ(qhblas_hvx_vector_add_af(input_arr1, nullptr, output, ARR_LEN), -1);

    // 5) input_arr2 NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_af(input_arr1, nullptr, output, 0), -1);

    // 6) input_arr2 NULL, output NULL, non‑zero length
    EXPECT_EQ(qhblas_hvx_vector_add_af(input_arr1, nullptr, nullptr, ARR_LEN), -1);

    // 7) input_arr2 NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_af(input_arr1, nullptr, nullptr, 0), -1);

    // 8) input_arr1 NULL, valid input_arr2 and output
    EXPECT_EQ(qhblas_hvx_vector_add_af(nullptr, input_arr2, output, ARR_LEN), -1);

    // 9) input_arr1 NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_af(nullptr, input_arr2, output, 0), -1);

    //10) input_arr1 NULL, output NULL, non‑zero length
    EXPECT_EQ(qhblas_hvx_vector_add_af(nullptr, input_arr2, nullptr, ARR_LEN), -1);

    //11) input_arr1 NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_af(nullptr, input_arr2, nullptr, 0), -1);

    //12) both inputs NULL, valid output
    EXPECT_EQ(qhblas_hvx_vector_add_af(nullptr, nullptr, output, ARR_LEN), -1);

    //13) both inputs NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_af(nullptr, nullptr, output, 0), -1);

    //14) both inputs NULL, output NULL, non‑zero length
    EXPECT_EQ(qhblas_hvx_vector_add_af(nullptr, nullptr, nullptr, ARR_LEN), -1);

    //15) both inputs NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_af(nullptr, nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorAddAFTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_add_af(input_arr1, input_arr2, output, ARR_LEN), 0);

    // Verify each element against the reference with a tolerance.
    // The original macro used a tolerance of 0.1f, we keep the same.
    const float tolerance = 0.1f;
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(output[i], ref_output[i], tolerance) << "index " << i;
    }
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
 * GoogleTest Migration Notes for test_vector_add_af.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_vector_add_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges/equivalence)
 *   - Boundary checks (special floating‑point values)
 *
 * Original macros/logic and replacements:
 *   - TEST_INIT_SPEC_VAL      -> InitSpecValues() helper (fills array with special values)
 *   - INIT_INPUT_FLOAT_INDEX -> InitInputFloat() helper (fills array with random values in ranges)
 *   - TEST_INVALID_INPUT_A2  -> Explicit EXPECT_EQ checks for each invalid combination
 *   - TEST_INPUT_AF2          -> Compute reference output and compare with EXPECT_NEAR
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include "qhmath.h"
#undef isnan
#undef isinf
#undef signbit
#include "qhblas.h"

#ifndef ARR_LEN
#define ARR_LEN 128
#endif
 

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
struct RangeF { float lo; float hi; };
static const RangeF ranges0[] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static const float spec_value[] = { 0.0f, -0.0f, -INFINITY, INFINITY, NAN };
static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);
static const size_t RANGE_CNT0    = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Test fixture                                                               */
class VectorAddAfTest : public ::testing::Test {
protected:
    float_a8_t input_arr1[ARR_LEN];
    float_a8_t input_arr2[ARR_LEN];
    float_a8_t output[ARR_LEN];
    float_a8_t ref_output[ARR_LEN];

    void SetUp() override {
        std::srand(12345);               // deterministic seed for reproducibility
        InitSpecValues(input_arr1);
        InitSpecValues(input_arr2);
        InitInputFloat(input_arr1);
        InitInputFloat(input_arr2);
    }

    /* Fill the whole array with a mixture of normal random values and the
       special floating‑point values defined in spec_value[]. */
    void InitSpecValues(float_a8_t* arr) {
        for (size_t i = 0; i < ARR_LEN; ++i) {
            // Every 20th element gets a special value (wrap around if needed)
            if (i % 20 == 0) {
                arr[i] = spec_value[(i / 20) % NUM_SPEC_VALUE];
            } else {
                arr[i] = 0.0f; // placeholder, will be overwritten by InitInputFloat
            }
        }
    }

    /* Populate array with random floats inside the defined ranges. */
    void InitInputFloat(float_a8_t* arr) {
        const size_t seg_len = (ARR_LEN / RANGE_CNT0) ? (ARR_LEN / RANGE_CNT0) : 1;
        for (size_t i = 0; i < ARR_LEN; ++i) {
            size_t seg = std::min(i / seg_len, RANGE_CNT0 - 1);
            float lo = ranges0[seg].lo;
            float hi = ranges0[seg].hi;
            float rnd = lo + (hi - lo) *
                (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
            // Preserve any special value already placed by InitSpecValues
            if (!std::isnan(arr[i]) && !std::isinf(arr[i])) {
                arr[i] = rnd;
            }
        }
    }

    /* Compute reference output: element‑wise addition. */
    void GenerateReferenceOutput(uint32_t size) {
        for (uint32_t i = 0; i < size; ++i) {
            ref_output[i] = input_arr1[i] + input_arr2[i];
        }
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input test                                                          */
TEST_F(VectorAddAfTest, InvalidInputs) {
    // Helper lambda to call the function and check the return code.
    auto call = [&](float_a8_t* a, float_a8_t* b,
                    float_a8_t* out, uint32_t sz) -> int {
        return qhblas_vector_add_af(a, b, out, sz);
    };

    // All combinations taken from the original test_data array.
    EXPECT_EQ(call(input_arr1, input_arr2, output, 0),          -1);
    EXPECT_EQ(call(input_arr1, input_arr2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(call(input_arr1, input_arr2, nullptr, 0),       -1);
    EXPECT_EQ(call(input_arr1, nullptr,   output, ARR_LEN), -1);
    EXPECT_EQ(call(input_arr1, nullptr,   output, 0),       -1);
    EXPECT_EQ(call(input_arr1, nullptr,   nullptr, ARR_LEN), -1);
    EXPECT_EQ(call(input_arr1, nullptr,   nullptr, 0),       -1);
    EXPECT_EQ(call(nullptr,   input_arr2, output, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr,   input_arr2, output, 0),       -1);
    EXPECT_EQ(call(nullptr,   input_arr2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr,   input_arr2, nullptr, 0),       -1);
    EXPECT_EQ(call(nullptr,   nullptr,   output, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr,   nullptr,   output, 0),       -1);
    EXPECT_EQ(call(nullptr,   nullptr,   nullptr, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr,   nullptr,   nullptr, 0),       -1);

    // Valid case – should succeed and produce correct output.
    ASSERT_EQ(call(input_arr1, input_arr2, output, static_cast<uint32_t>(ARR_LEN)), 0);
    GenerateReferenceOutput(static_cast<uint32_t>(ARR_LEN));
    for (size_t i = 0; i < ARR_LEN; ++i) {
        // Use a small tolerance to accommodate floating‑point rounding.
        // EXPECT_NEAR(output[i], ref_output[i], 1e-6f) << "Mismatch at index " << i;
        float out  = output[i];
        float ref  = ref_output[i];

        if (std::isnan(ref)) {
            // Both should be NaN
            EXPECT_TRUE(std::isnan(out)) << "Expected NaN at index " << i
                                        << " but got " << out;
        } else if (std::isinf(ref)) {
            // Both should be the same infinity sign
            EXPECT_TRUE(std::isinf(out)) << "Expected Inf at index " << i
                                        << " but got " << out;
            // Optional: also check sign
            if (std::isinf(out)) {
                EXPECT_EQ(std::signbit(ref), std::signbit(out))
                    << "Infinity sign mismatch at index " << i;
            }
        } else {
            EXPECT_NEAR(out, ref, 1e-6f) << "Mismatch at index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Accuracy test for full length                                               */
TEST_F(VectorAddAfTest, AccuracyFullLength) {
    ASSERT_EQ(qhblas_vector_add_af(input_arr1, input_arr2, output,
                                   static_cast<uint32_t>(ARR_LEN)), 0);
    GenerateReferenceOutput(static_cast<uint32_t>(ARR_LEN));
    for (size_t i = 0; i < ARR_LEN; ++i) {
        // EXPECT_NEAR(output[i], ref_output[i], 1e-6f) << "Mismatch at index " << i;
        float out  = output[i];
        float ref  = ref_output[i];

        if (std::isnan(ref)) {
            // Both should be NaN
            EXPECT_TRUE(std::isnan(out)) << "Expected NaN at index " << i
                                        << " but got " << out;
        } else if (std::isinf(ref)) {
            // Both should be the same infinity sign
            EXPECT_TRUE(std::isinf(out)) << "Expected Inf at index " << i
                                        << " but got " << out;
            // Optional: also check sign
            if (std::isinf(out)) {
                EXPECT_EQ(std::signbit(ref), std::signbit(out))
                    << "Infinity sign mismatch at index " << i;
            }
        } else {
            EXPECT_NEAR(out, ref, 1e-6f) << "Mismatch at index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Randomized reseed test – checks that different seeds still give correct   */
/* results.                                                                    */
TEST_F(VectorAddAfTest, RandomizedReseededAccuracy) {
    std::srand(54321);                     // new deterministic seed
    InitInputFloat(input_arr1);
    InitInputFloat(input_arr2);
    // (spec values remain untouched – they are still part of the arrays)

    ASSERT_EQ(qhblas_vector_add_af(input_arr1, input_arr2, output,
                                   static_cast<uint32_t>(ARR_LEN)), 0);
    GenerateReferenceOutput(static_cast<uint32_t>(ARR_LEN));
    for (size_t i = 0; i < ARR_LEN; ++i) {
        float out  = output[i];
        float ref  = ref_output[i];

        if (std::isnan(ref)) {
            EXPECT_TRUE(std::isnan(out)) << "Expected NaN at index " << i << " but got " << out;
        } else if (std::isinf(ref)) {
            EXPECT_TRUE(std::isinf(out)) << "Expected Inf at index " << i << " but got " << out;
            if (std::isinf(out)) {
                EXPECT_EQ(std::signbit(ref), std::signbit(out))
                    << "Infinity sign mismatch at index " << i;
            }
        } else {
            EXPECT_NEAR(out, ref, 1e-6f) << "Mismatch at index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point – can be omitted if linked with gtest_main                */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif
