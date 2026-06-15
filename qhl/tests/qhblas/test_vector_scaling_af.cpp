#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_scaling_af.c:
 * -------------------------------------------------------
 * Original logic tested qhblas_hvx_vector_scaling_af with:
 *   - Invalid inputs (NULL pointers, zero length)
 *   - Positive case (valid input and output arrays)
 *   - Typical flow (random ranges for input values)
 *   - Boundary checks (none explicit beyond invalid/valid)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT          -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_SCALE  -> Explicit EXPECT_EQ checks for each invalid scenario
 *   - TEST_INPUT_SCALE_QFLOAT32_T -> generate_ref_output() using scalar multiplication and
 *                                    element‑wise EXPECT_NEAR with tolerance 0.0001f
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
    { -1000.0f, -100.0f },
    { -100.0f,   100.0f },
    {  100.0f,  1000.0f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);
static const float scale_factor = 0.3f;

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
/* Reference generation (scalar version of the scaling)                      */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const float *in, float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = in[i] * scale_factor;
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorScalingAFTest : public ::testing::Test {
protected:
    float input_arr[ARR_LEN];
    float output[ARR_LEN];
    float ref_output[ARR_LEN];

    void SetUp() override {
        /* Initialise input with random values in the defined ranges */
        fill_random_range(input_arr, ARR_LEN);
        /* Compute reference output */
        generate_ref_output(input_arr, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorScalingAFTest, InvalidInputs) {
    /* 1) length == 0, valid pointers */
    EXPECT_EQ(qhblas_hvx_vector_scaling_af(input_arr, scale_factor, output, 0), -1);

    /* 2) output NULL, non‑zero length */
    EXPECT_EQ(qhblas_hvx_vector_scaling_af(input_arr, scale_factor, nullptr, ARR_LEN), -1);

    /* 3) output NULL, length == 0 */
    EXPECT_EQ(qhblas_hvx_vector_scaling_af(input_arr, scale_factor, nullptr, 0), -1);

    /* 4) input NULL, valid output */
    EXPECT_EQ(qhblas_hvx_vector_scaling_af(nullptr, scale_factor, output, ARR_LEN), -1);

    /* 5) input NULL, length == 0 */
    EXPECT_EQ(qhblas_hvx_vector_scaling_af(nullptr, scale_factor, output, 0), -1);

    /* 6) both input and output NULL, non‑zero length */
    EXPECT_EQ(qhblas_hvx_vector_scaling_af(nullptr, scale_factor, nullptr, ARR_LEN), -1);

    /* 7) both input and output NULL, length == 0 */
    EXPECT_EQ(qhblas_hvx_vector_scaling_af(nullptr, scale_factor, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorScalingAFTest, ValidInput) {
    /* Execute the function under test */
    EXPECT_EQ(qhblas_hvx_vector_scaling_af(input_arr, scale_factor, output, ARR_LEN), 0);

    /* Verify each element against the reference with a tolerance */
    const float tolerance = 0.0001f;   // matches TEST_INPUT_SCALE_QFLOAT32_T tolerance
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
 * GoogleTest Migration Notes for test_vector_scaling_af.c:
 * -------------------------------------------------------
 * Original logic tested qhblas_vector_scaling_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges/equivalence)
 *   - Boundary checks (special floating‑point values)
 *
 * Original macros/logic and replacements:
 *   - TEST_INIT_SPEC_VAL          -> Hand‑rolled InitInputFloat with spec values
 *   - INIT_INPUT_FLOAT_INDEX     -> InitInputFloat helper using ranges0
 *   - TEST_INVALID_INPUT_SCALE   -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_SCALE_FLOAT     -> Valid case with reference generation and EXPECT_NEAR
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include "qhmath.h"
#include "qhblas.h"

static const size_t ARR_LEN = 128;          // assumed length (matches test suite expectations)

struct RangeF { float lo; float hi; };
static const RangeF ranges0[] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static const float spec_value[] = { 0.0f, -0.0f, -INFINITY, INFINITY, NAN };
static const float scale_factor = 2.348f;

class VectorScalingAfTest : public ::testing::Test {
protected:
    float_a8_t input_arr[ARR_LEN];
    float_a8_t output[ARR_LEN];
    float_a8_t ref_output[ARR_LEN];

    void SetUp() override {
        std::srand(12345);
        InitInputFloat(input_arr, ARR_LEN);
    }

    // Fill array with a mix of special values and random values within the defined ranges.
    void InitInputFloat(float_a8_t* arr, size_t len) {
        const size_t spec_cnt = sizeof(spec_value) / sizeof(spec_value[0]);
        // First place special values (cycling if len > spec_cnt)
        for (size_t i = 0; i < len; ++i) {
            if (i < spec_cnt) {
                arr[i] = spec_value[i];
            } else {
                // Distribute random values across the four ranges
                size_t seg = (i - spec_cnt) % (sizeof(ranges0) / sizeof(ranges0[0]));
                float lo = ranges0[seg].lo;
                float hi = ranges0[seg].hi;
                float rnd = lo + (hi - lo) *
                    (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
                arr[i] = rnd;
            }
        }
    }

    // Reference computation: element‑wise multiplication by the constant scale factor.
    void GenerateReference(uint32_t size) {
        for (uint32_t i = 0; i < size; ++i) {
            ref_output[i] = input_arr[i] * scale_factor;
        }
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests – mirrors the original test_invalid_fscale table       */
TEST_F(VectorScalingAfTest, InvalidInputs) {
    // Helper lambda to call the function and capture return value
    auto call = [](float_a8_t* in, float sf, float_a8_t* out, uint32_t sz) {
        return qhblas_vector_scaling_af(in, sf, out, sz);
    };

    // 1) size == 0 (valid pointers)
    EXPECT_EQ(call(input_arr, scale_factor, output, 0), -1);

    // 2) output == nullptr, size > 0
    EXPECT_EQ(call(input_arr, scale_factor, nullptr, ARR_LEN), -1);

    // 3) output == nullptr, size == 0
    EXPECT_EQ(call(input_arr, scale_factor, nullptr, 0), -1);

    // 4) input == nullptr, size > 0
    EXPECT_EQ(call(nullptr, scale_factor, output, ARR_LEN), -1);

    // 5) input == nullptr, size == 0
    EXPECT_EQ(call(nullptr, scale_factor, output, 0), -1);

    // 6) both input and output nullptr, size > 0
    EXPECT_EQ(call(nullptr, scale_factor, nullptr, ARR_LEN), -1);

    // 7) both input and output nullptr, size == 0
    EXPECT_EQ(call(nullptr, scale_factor, nullptr, 0), -1);

    // 8) Valid case – should succeed
    EXPECT_EQ(call(input_arr, scale_factor, output, static_cast<uint32_t>(ARR_LEN)), 0);
}

/* -------------------------------------------------------------------------- */
/* Accuracy test – full length with default seed */
TEST_F(VectorScalingAfTest, AccuracyFullLength) {
    ASSERT_EQ(qhblas_vector_scaling_af(input_arr, scale_factor, output,
                                      static_cast<uint32_t>(ARR_LEN)), 0);
    GenerateReference(static_cast<uint32_t>(ARR_LEN));

    const float kTol = 1e-6f;
    for (size_t i = 0; i < ARR_LEN; ++i) {
        // Use EXPECT_NEAR for floating‑point comparison; NaNs compare equal only if both are NaN
        if (std::isnan(ref_output[i])) {
            EXPECT_TRUE(std::isnan(output[i])) << "index " << i;
        } else if (std::isinf(ref_output[i])) {
            EXPECT_EQ(output[i], ref_output[i]) << "index " << i;
        } else {
            EXPECT_NEAR(output[i], ref_output[i], kTol) << "index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Accuracy test – reseeded random data */
TEST_F(VectorScalingAfTest, RandomizedReseededAccuracy) {
    std::srand(54321);
    InitInputFloat(input_arr, ARR_LEN);   // regenerate inputs with new seed

    ASSERT_EQ(qhblas_vector_scaling_af(input_arr, scale_factor, output,
                                      static_cast<uint32_t>(ARR_LEN)), 0);
    GenerateReference(static_cast<uint32_t>(ARR_LEN));

    const float kTol = 1e-6f;
    for (size_t i = 0; i < ARR_LEN; ++i) {
       if (std::isnan(ref_output[i])) {
            EXPECT_TRUE(std::isnan(output[i])) << "index " << i;
        } else if (std::isinf(ref_output[i])) {
            // Both should be the same infinity
            EXPECT_EQ(output[i], ref_output[i]) << "index " << i;
        } else {
            EXPECT_NEAR(output[i], ref_output[i], kTol) << "index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point – omit if linking against gtest_main */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif
