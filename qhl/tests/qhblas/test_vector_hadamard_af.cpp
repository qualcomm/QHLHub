#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_hadamard_af.c:
 * -------------------------------------------------------
 * Original logic tested qhblas_hvx_vector_hadamard_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (none specific, but full‑range random values)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT               -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A2          -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_QFLOAT32_A2_T       -> Valid‑input test with tolerance check (EXPECT_NEAR)
 *   - generate_ref_output            -> generate_ref_output() helper (scalar multiplication)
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
/* Reference generation (scalar multiplication)                               */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const float *in1, const float *in2,
                                float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = in1[i] * in2[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class HadamardAFTest : public ::testing::Test {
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
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(HadamardAFTest, InvalidInputs) {
    // 1) length == 0, all pointers valid
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(input_arr1, input_arr2, output, 0), -1);

    // 2) output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 3) output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(input_arr1, input_arr2, nullptr, 0), -1);

    // 4) input_arr2 NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(input_arr1, nullptr, output, ARR_LEN), -1);

    // 5) input_arr2 NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(input_arr1, nullptr, output, 0), -1);

    // 6) input_arr2 NULL, output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(input_arr1, nullptr, nullptr, ARR_LEN), -1);

    // 7) input_arr2 NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(input_arr1, nullptr, nullptr, 0), -1);

    // 8) input_arr1 NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(nullptr, input_arr2, output, ARR_LEN), -1);

    // 9) input_arr1 NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(nullptr, input_arr2, output, 0), -1);

    //10) input_arr1 NULL, output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(nullptr, input_arr2, nullptr, ARR_LEN), -1);

    //11) input_arr1 NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(nullptr, input_arr2, nullptr, 0), -1);

    //12) both inputs NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(nullptr, nullptr, output, ARR_LEN), -1);

    //13) both inputs NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(nullptr, nullptr, output, 0), -1);

    //14) both inputs NULL, output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(nullptr, nullptr, nullptr, ARR_LEN), -1);

    //15) both inputs NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(nullptr, nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(HadamardAFTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_hadamard_af(input_arr1, input_arr2, output, ARR_LEN), 0);

    // Verify each element against the reference with a tolerance
    const float tolerance = 1e-5f;
    for (size_t i = 0; i < ARR_LEN; ++i) {
        if (std::isnan(ref_output[i])) {
            EXPECT_TRUE(std::isnan(output[i]))
                << "index " << i << ": expected NaN";
        } else if (std::isinf(ref_output[i])) {
            EXPECT_TRUE(std::isinf(output[i]) &&
                        (std::signbit(ref_output[i]) == std::signbit(output[i])))
                << "index " << i << ": expected " << ref_output[i];
        } else {
            EXPECT_NEAR(output[i], ref_output[i], tolerance)
                << "index " << i;
        }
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
 * GoogleTest Migration Notes for test_vector_hadamard_af.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_vector_hadamard_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges/equivalence)
 *   - Boundary checks (special float values)
 *
 * Original macros/logic and replacements:
 *   - TEST_INIT_SPEC_VAL   -> FillSpecValues() helper (cycles through special values)
 *   - INIT_INPUT_FLOAT_INDEX -> InitInputFloat() helper (random values within ranges)
 *   - TEST_INVALID_INPUT_A2 -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_AF2       -> Valid case wrapped in ASSERT/EXPECT checks
 *   - generate_ref_output -> GenerateReference() inline helper
 *   - Parameter loops       -> Hand‑written test cases (invalid + two accuracy tests)
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>        // for INFINITY, NAN
#include "qhmath.h"
#include "qhblas.h"

static const size_t ARR_LEN = 128;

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
class VectorHadamardAfTest : public ::testing::Test {
protected:
    float_a8_t input_arr1[ARR_LEN];
    float_a8_t input_arr2[ARR_LEN];
    float_a8_t output[ARR_LEN];
    float_a8_t ref_output[ARR_LEN];

    void SetUp() override {
        std::srand(12345);               // deterministic seed for reproducibility
        FillSpecValues(input_arr1, ARR_LEN);
        FillSpecValues(input_arr2, ARR_LEN);
        InitInputFloat(input_arr1, ARR_LEN);
        InitInputFloat(input_arr2, ARR_LEN);
    }

    /* Fill each element with a cycling special value (0, -0, -inf, inf, NaN) */
    void FillSpecValues(float_a8_t* arr, size_t len) {
        for (size_t i = 0; i < len; ++i) {
            arr[i] = spec_value[i % NUM_SPEC_VALUE];
        }
    }

    /* Populate array with random floats inside the defined ranges */
    void InitInputFloat(float_a8_t* arr, size_t len) {
        const size_t seg_len = (len / RANGE_CNT0) ? (len / RANGE_CNT0) : 1;
        for (size_t i = 0; i < len; ++i) {
            size_t seg = std::min(i / seg_len, RANGE_CNT0 - 1);
            float lo = ranges0[seg].lo;
            float hi = ranges0[seg].hi;
            float rnd = lo + (hi - lo) *
                (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
            arr[i] = rnd;
        }
    }

    /* Reference Hadamard (element‑wise) product */
    void GenerateReference(uint32_t size) {
        for (uint32_t i = 0; i < size; ++i) {
            ref_output[i] = input_arr1[i] * input_arr2[i];
        }
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input test                                                          */
TEST_F(VectorHadamardAfTest, InvalidInputs) {
    // size = 0
    EXPECT_EQ(qhblas_vector_hadamard_af(input_arr1, input_arr2, output, 0), -1);

    // nullptr output
    EXPECT_EQ(qhblas_vector_hadamard_af(input_arr1, input_arr2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_vector_hadamard_af(input_arr1, input_arr2, nullptr, 0), -1);

    // nullptr second input
    EXPECT_EQ(qhblas_vector_hadamard_af(input_arr1, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhblas_vector_hadamard_af(input_arr1, nullptr, output, 0), -1);
    EXPECT_EQ(qhblas_vector_hadamard_af(input_arr1, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_vector_hadamard_af(input_arr1, nullptr, nullptr, 0), -1);

    // nullptr first input
    EXPECT_EQ(qhblas_vector_hadamard_af(nullptr, input_arr2, output, ARR_LEN), -1);
    EXPECT_EQ(qhblas_vector_hadamard_af(nullptr, input_arr2, output, 0), -1);
    EXPECT_EQ(qhblas_vector_hadamard_af(nullptr, input_arr2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_vector_hadamard_af(nullptr, input_arr2, nullptr, 0), -1);

    // both inputs nullptr
    EXPECT_EQ(qhblas_vector_hadamard_af(nullptr, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhblas_vector_hadamard_af(nullptr, nullptr, output, 0), -1);
    EXPECT_EQ(qhblas_vector_hadamard_af(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_vector_hadamard_af(nullptr, nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Accuracy test – full length                                                 */
TEST_F(VectorHadamardAfTest, AccuracyFullLength) {
    ASSERT_EQ(qhblas_vector_hadamard_af(input_arr1, input_arr2, output,
                                        static_cast<uint32_t>(ARR_LEN)), 0);
    GenerateReference(static_cast<uint32_t>(ARR_LEN));
    for (size_t i = 0; i < ARR_LEN; ++i) {
        // Use EXPECT_NEAR to tolerate floating‑point rounding
        EXPECT_NEAR(output[i], ref_output[i], 1e-6f) << "Mismatch at index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Accuracy test – reseeded random data                                        */
TEST_F(VectorHadamardAfTest, RandomizedReseededAccuracy) {
    std::srand(54321);                     // different deterministic seed
    InitInputFloat(input_arr1, ARR_LEN);
    InitInputFloat(input_arr2, ARR_LEN);

    ASSERT_EQ(qhblas_vector_hadamard_af(input_arr1, input_arr2, output,
                                        static_cast<uint32_t>(ARR_LEN)), 0);
    GenerateReference(static_cast<uint32_t>(ARR_LEN));
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(output[i], ref_output[i], 1e-6f) << "Mismatch at index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point (optional – omit if linking with gtest_main)               */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif
