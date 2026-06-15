#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_f_vector_self_max_af.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_f_vector_self_max_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, expected max)
 *   - Typical flow (random ranges for input values)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT          -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A1    -> Explicit EXPECT_EQ checks for each invalid scenario
 *   - TEST_INPUT_SCALAR_QFLOAT32-> generate_ref_output() helper and element‑wise EXPECT_FLOAT_EQ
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
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static float generate_ref_output(const float *in, uint32_t size) {
    float max_val = in[0];
    for (uint32_t i = 1; i < size; ++i) {
        if (in[i] > max_val) {
            max_val = in[i];
        }
    }
    return max_val;
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorSelfMaxAFTest : public ::testing::Test {
protected:
    float input_arr[ARR_LEN];
    float output;   // scalar output from the HVX routine

    void SetUp() override {
        // Initialise the whole array with random values in the defined ranges
        fill_random_range(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSelfMaxAFTest, InvalidInputs) {
    // 1) length == 0 (valid pointers)
    EXPECT_EQ(qhblas_hvx_f_vector_self_max_af(input_arr, &output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_f_vector_self_max_af(input_arr, nullptr, ARR_LEN), -1);

    // 3) both pointers valid but length == 0 (already covered above)
    //    (re‑checking for clarity)
    EXPECT_EQ(qhblas_hvx_f_vector_self_max_af(input_arr, &output, 0), -1);

    // 4) input pointer NULL, output valid
    EXPECT_EQ(qhblas_hvx_f_vector_self_max_af(nullptr, &output, ARR_LEN), -1);

    // 5) input pointer NULL, length == 0
    EXPECT_EQ(qhblas_hvx_f_vector_self_max_af(nullptr, &output, 0), -1);

    // 6) both pointers NULL, length > 0
    EXPECT_EQ(qhblas_hvx_f_vector_self_max_af(nullptr, nullptr, ARR_LEN), -1);

    // 7) both pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_f_vector_self_max_af(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSelfMaxAFTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_f_vector_self_max_af(input_arr, &output, ARR_LEN), 0);

    // Compute reference max using scalar logic
    float ref = generate_ref_output(input_arr, ARR_LEN);

    // Verify the scalar output matches the reference within a small tolerance
    const float tolerance = 1e-6f;
    EXPECT_NEAR(output, ref, tolerance) << "Expected max: " << ref << ", got: " << output;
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
 * GoogleTest Migration Notes for test_vector_max_af.c:
 * ----------------------------------------------------
 * This version migrates the legacy accuracy test for
 *   qhblas_f_vector_self_max_af
 * preserving coverage of:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, non‑zero size)
 *   - Typical flow (randomized data across defined ranges)
 *   - Boundary checks (size == 0, null pointers)
 *
 * Replacements performed:
 *   - INIT_INPUT_FLOAT   -> InitInputFloat() helper in SetUp()
 *   - TEST_INVALID_INPUT_A1 -> explicit EXPECT_EQ checks in InvalidInputs test
 *   - TEST_INPUT_SCALAR_FLOAT -> explicit call + reference generation + EXPECT_NEAR
 *   - generate_ref_output -> GenerateReferenceMax() static helper
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include "qhmath.h"
#include "qhblas.h"

static const size_t ARR_LEN = 128;

/* Range definition used to fill the input array with diverse values */
struct RangeF { float lo; float hi; };
static const RangeF ranges0[] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

class VectorMaxAfTest : public ::testing::Test {
protected:
    float input_arr[ARR_LEN];
    float output;   // scalar result from the kernel

    void SetUp() override {
        std::srand(12345);               // deterministic seed for reproducibility
        InitInputFloat(input_arr, ARR_LEN);
    }

    /* Fill an array with random floats drawn from the defined ranges */
    void InitInputFloat(float* arr, size_t len) {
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

    /* Reference implementation: maximum value in the first 'size' elements */
    static float GenerateReferenceMax(const float* arr, uint32_t size) {
        float max_val = arr[0];
        for (uint32_t i = 0; i < size; ++i) {
            if (arr[i] > max_val) max_val = arr[i];
        }
        return max_val;
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid input tests – mirrors the legacy test_invalid_f1 table               */
TEST_F(VectorMaxAfTest, InvalidInputsExplicit) {
    /* 1. size == 0 */
    EXPECT_EQ(qhblas_f_vector_self_max_af(input_arr, &output, 0), -1);

    /* 2. output pointer NULL */
    EXPECT_EQ(qhblas_f_vector_self_max_af(input_arr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_self_max_af(input_arr, nullptr, 0), -1);

    /* 3. input pointer NULL */
    EXPECT_EQ(qhblas_f_vector_self_max_af(nullptr, &output, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_self_max_af(nullptr, &output, 0), -1);
    EXPECT_EQ(qhblas_f_vector_self_max_af(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_self_max_af(nullptr, nullptr, 0), -1);

    /* 4. Valid case – should succeed */
    output = 0.0f;
    ASSERT_EQ(qhblas_f_vector_self_max_af(input_arr, &output,
                                          static_cast<uint32_t>(ARR_LEN)), 0);
    float ref = GenerateReferenceMax(input_arr,
                                      static_cast<uint32_t>(ARR_LEN));
    EXPECT_NEAR(output, ref, 1e-6f);
}

/* -------------------------------------------------------------------------- */
/* Accuracy test with the default deterministic seed */
TEST_F(VectorMaxAfTest, AccuracyFullLength) {
    output = 0.0f;
    ASSERT_EQ(qhblas_f_vector_self_max_af(input_arr, &output,
                                          static_cast<uint32_t>(ARR_LEN)), 0);
    float ref = GenerateReferenceMax(input_arr,
                                      static_cast<uint32_t>(ARR_LEN));
    EXPECT_NEAR(output, ref, 1e-6f);
}

/* -------------------------------------------------------------------------- */
/* Randomized test – reseed and re‑initialize inputs to verify robustness */
TEST_F(VectorMaxAfTest, RandomizedReseededAccuracy) {
    std::srand(54321);                     // different seed
    InitInputFloat(input_arr, ARR_LEN);    // refill with new random data

    output = 0.0f;
    ASSERT_EQ(qhblas_f_vector_self_max_af(input_arr, &output,
                                          static_cast<uint32_t>(ARR_LEN)), 0);
    float ref = GenerateReferenceMax(input_arr,
                                      static_cast<uint32_t>(ARR_LEN));
    EXPECT_NEAR(output, ref, 1e-6f);
}

/* -------------------------------------------------------------------------- */
/* Main entry point – required only when not linking against gtest_main */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif
