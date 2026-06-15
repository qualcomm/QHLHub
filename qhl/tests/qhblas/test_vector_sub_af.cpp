#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_sub_af.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_hvx_vector_sub_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (none specific beyond range)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT               -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A2(...)    -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_QFLOAT32_A2_T(...) -> Valid‑input test with tolerance (0.1f) and element‑wise EXPECT_NEAR
 *   - generate_ref_output           -> generate_ref_output() using scalar subtraction
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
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
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const float *in1, const float *in2,
                                float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = in1[i] - in2[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorSubAFTest : public ::testing::Test {
protected:
    float input_arr1[ARR_LEN];
    float input_arr2[ARR_LEN];
    float output[ARR_LEN];
    float ref_output[ARR_LEN];

    void SetUp() override {
        fill_random_range(input_arr1, ARR_LEN);
        fill_random_range(input_arr2, ARR_LEN);
        generate_ref_output(input_arr1, input_arr2, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries with expect_res = -1)                 */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSubAFTest, InvalidInputs) {
    // 1) output NULL
    EXPECT_EQ(qhblas_hvx_vector_sub_af(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 2) length == 0 (both inputs valid)
    EXPECT_EQ(qhblas_hvx_vector_sub_af(input_arr1, input_arr2, output, 0), -1);

    // 3) first input NULL
    EXPECT_EQ(qhblas_hvx_vector_sub_af(nullptr, input_arr2, output, ARR_LEN), -1);

    // 4) second input NULL
    EXPECT_EQ(qhblas_hvx_vector_sub_af(input_arr1, nullptr, output, ARR_LEN), -1);

    // 5) both inputs NULL, output valid
    EXPECT_EQ(qhblas_hvx_vector_sub_af(nullptr, nullptr, output, ARR_LEN), -1);

    // 6) all NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_af(nullptr, nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSubAFTest, ValidInput) {
    const float tolerance = 0.1f;   // matches original TEST_INPUT_QFLOAT32_A2_T macro

    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_sub_af(input_arr1, input_arr2, output, ARR_LEN), 0);

    // Verify each element against the reference with the given tolerance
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
 * GoogleTest Migration Notes for test_vector_sub_af.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_vector_sub_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges/equivalence)
 *   - Boundary checks (special floating‑point values)
 *
 * Original macros/logic and replacements:
 *   - TEST_INIT_SPEC_VAL      -> Handled in SetUp() by injecting special values
 *   - INIT_INPUT_FLOAT_INDEX -> Replaced by InitInputFloat() helper
 *   - TEST_INVALID_INPUT_A2  -> Replaced by explicit EXPECT_EQ checks in InvalidInputs test
 *   - TEST_INPUT_AF2          -> Replaced by AccuracyFullLength and RandomizedReseededAccuracy tests
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include "qhmath.h"
#include "qhblas.h"
#undef signbit


/* -------------------------------------------------------------------------- */
/* Constants and test data                                                    */
/* -------------------------------------------------------------------------- */
static const size_t ARR_LEN = 128;   // typical length used in original tests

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
/* Helper functions                                                            */
/* -------------------------------------------------------------------------- */
static void InitInputFloat(float_a8_t* arr, size_t len) {
    std::srand(12345);  // deterministic seed for reproducibility
    const size_t seg_len = (len / RANGE_CNT0) ? (len / RANGE_CNT0) : 1;
    for (size_t i = 0; i < len; ++i) {
        size_t seg = std::min(i / seg_len, RANGE_CNT0 - 1);
        float lo = ranges0[seg].lo;
        float hi = ranges0[seg].hi;
        float rnd = lo + (hi - lo) *
                    (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
        // Occasionally inject a special value to mimic TEST_INIT_SPEC_VAL
        if ((i % (len / NUM_SPEC_VALUE + 1)) == 0) {
            arr[i] = spec_value[(i / (len / NUM_SPEC_VALUE + 1)) % NUM_SPEC_VALUE];
        } else {
            arr[i] = rnd;
        }
    }
}

static void GenerateReferenceOutput(const float_a8_t* a,
                                    const float_a8_t* b,
                                    float_a8_t* out,
                                    uint32_t size) {
    for (uint32_t i = 0; i < size; ++i) {
        out[i] = a[i] - b[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture                                                                */
/* -------------------------------------------------------------------------- */
class VectorSubAfTest : public ::testing::Test {
protected:
    float_a8_t input_arr1[ARR_LEN];
    float_a8_t input_arr2[ARR_LEN];
    float_a8_t output[ARR_LEN];
    float_a8_t ref_output[ARR_LEN];

    void SetUp() override {
        InitInputFloat(input_arr1, ARR_LEN);
        InitInputFloat(input_arr2, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests                                                         */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSubAfTest, InvalidInputsExplicit) {
    // size = 0
    EXPECT_EQ(qhblas_vector_sub_af(input_arr1, input_arr2, output, 0), -1);

    // nullptr output
    EXPECT_EQ(qhblas_vector_sub_af(input_arr1, input_arr2, nullptr,
                                   static_cast<uint32_t>(ARR_LEN)), -1);
    // nullptr output & size 0
    EXPECT_EQ(qhblas_vector_sub_af(input_arr1, input_arr2, nullptr, 0), -1);

    // nullptr a
    EXPECT_EQ(qhblas_vector_sub_af(nullptr, input_arr2, output,
                                   static_cast<uint32_t>(ARR_LEN)), -1);
    EXPECT_EQ(qhblas_vector_sub_af(nullptr, input_arr2, output, 0), -1);
    EXPECT_EQ(qhblas_vector_sub_af(nullptr, input_arr2, nullptr,
                                   static_cast<uint32_t>(ARR_LEN)), -1);
    EXPECT_EQ(qhblas_vector_sub_af(nullptr, input_arr2, nullptr, 0), -1);

    // nullptr b
    EXPECT_EQ(qhblas_vector_sub_af(input_arr1, nullptr, output,
                                   static_cast<uint32_t>(ARR_LEN)), -1);
    EXPECT_EQ(qhblas_vector_sub_af(input_arr1, nullptr, output, 0), -1);
    EXPECT_EQ(qhblas_vector_sub_af(input_arr1, nullptr, nullptr,
                                   static_cast<uint32_t>(ARR_LEN)), -1);
    EXPECT_EQ(qhblas_vector_sub_af(input_arr1, nullptr, nullptr, 0), -1);

    // both a and b nullptr
    EXPECT_EQ(qhblas_vector_sub_af(nullptr, nullptr, output,
                                   static_cast<uint32_t>(ARR_LEN)), -1);
    EXPECT_EQ(qhblas_vector_sub_af(nullptr, nullptr, output, 0), -1);
    EXPECT_EQ(qhblas_vector_sub_af(nullptr, nullptr, nullptr,
                                   static_cast<uint32_t>(ARR_LEN)), -1);
    EXPECT_EQ(qhblas_vector_sub_af(nullptr, nullptr, nullptr, 0), -1);

    // Valid call – should succeed
    ASSERT_EQ(qhblas_vector_sub_af(input_arr1, input_arr2, output,
                                   static_cast<uint32_t>(ARR_LEN)), 0);
}

/* -------------------------------------------------------------------------- */
/* Accuracy tests (full length)                                               */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSubAfTest, AccuracyFullLength) {
    ASSERT_EQ(qhblas_vector_sub_af(input_arr1, input_arr2, output,
                                   static_cast<uint32_t>(ARR_LEN)), 0);
    GenerateReferenceOutput(input_arr1, input_arr2, ref_output,
                            static_cast<uint32_t>(ARR_LEN));

    const float tol = 1e-6f;
    for (size_t i = 0; i < ARR_LEN; ++i) {
        if (std::isnan(ref_output[i])) {
            EXPECT_TRUE(std::isnan(output[i])) << "index " << i;
        } else if (std::isinf(ref_output[i])) {
            EXPECT_EQ(std::signbit(ref_output[i]), std::signbit(output[i]))
                << "sign mismatch at index " << i;
            EXPECT_TRUE(std::isinf(output[i])) << "index " << i;
        } else {
            EXPECT_NEAR(output[i], ref_output[i], tol) << "index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Randomized reseeded accuracy test                                           */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSubAfTest, RandomizedReseededAccuracy) {
    std::srand(54321);  // different seed
    InitInputFloat(input_arr1, ARR_LEN);
    InitInputFloat(input_arr2, ARR_LEN);

    ASSERT_EQ(qhblas_vector_sub_af(input_arr1, input_arr2, output,
                                   static_cast<uint32_t>(ARR_LEN)), 0);
    GenerateReferenceOutput(input_arr1, input_arr2, ref_output,
                            static_cast<uint32_t>(ARR_LEN));

    const float tol = 1e-6f;
    for (size_t i = 0; i < ARR_LEN; ++i) {
        if (std::isnan(ref_output[i])) {
            EXPECT_TRUE(std::isnan(output[i])) << "index " << i;
        } else if (std::isinf(ref_output[i])) {
            EXPECT_EQ(std::signbit(ref_output[i]), std::signbit(output[i]))
                << "sign mismatch at index " << i;
            EXPECT_TRUE(std::isinf(output[i])) << "index " << i;
        } else {
            EXPECT_NEAR(output[i], ref_output[i], tol) << "index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main (optional – required only if not linking with gtest_main)             */
/* -------------------------------------------------------------------------- */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif
