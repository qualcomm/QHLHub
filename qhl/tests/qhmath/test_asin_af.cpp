#if RUN_ON_HVX == 1

/**=============================================================================
@file
    test_asin_af.c

@brief
    Accuracy test for qhmath_hvx_asin_af function

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#if __HEXAGON_ARCH__ >= 68

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "qhmath_hvx.h"
#include <math.h>
#include "qhblas_test.h"

static range_float_t ranges0[] =
{
    {  -1.0f,   1.0f }
};


static float input[ARR_LEN];
static float ref_output[ARR_LEN];
static float output[ARR_LEN];

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(*ranges0))

inline static void Generate_input_float(float* input1, uint32_t length, range_float_t* range)
{
    for (uint32_t i = 0; i < length; ++i)
    {
        uint32_t range_index = i % RANGE_CNT0;
        float lo = range[range_index].lo;
        float hi = range[range_index].hi;

        input1[i] = lo + (hi - lo) * i / length;
    }
}

inline static void generate_ref_output(uint32_t size)
{
    for (uint32_t i = 0; i < size; ++i)
    {
        ref_output[i] = asin(input[i]);
    }
}

int main(void)
{
    uint32_t pass = 0;
    uint32_t fail = 0;

    printf("Test for qhmath_hvx_asin_af function:\n");

    Generate_input_float(input, ARR_LEN, ranges0);

    generate_ref_output(ARR_LEN);

    for (uint32_t i = ARR_LEN; i <= ARR_LEN; ++i)
    {
        memset(output, 0, sizeof(__typeof__(*output)) * ARR_LEN);

        qhmath_hvx_asin_af(input, output, i);

        for (uint32_t j = 0; j < i; ++j)
        {
            float error = ref_output[j] - output[j];
            if (error < 0)
                error = -error;

            float error_percent = fabsf((ref_output[j]-output[j])/(ref_output[j]))*100.0f;

            // TODO: This error threshold is only for sdk 4.2, we will fix it in the next release.
            if (error_percent > 10.5)
            {
                printf("Error:\tx = { %.7f } | "
                       "qhmath_hvx_asin_af(x) = %.7e | OK = %.7e "
                       "| error_percent = %2.5f "
                       "| vector length = %u | i = %u\n",
                       input[j], output[j],
                       ref_output[j],
                       error_percent, i, j);
                ++fail;
            }
            else
            {
                ++pass;
            }
        }
    }

    printf("%s ", (fail == 0) ? "PASSED" : "FAILED");
    printf("(%u tests passed, %u failed)\n", pass, fail);

    return 0;

}
#else
int main(void)
{
    return 0;
}
#endif

#else

/**
 * GoogleTest Migration Notes for test_asin_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_asin_af (vectorized asin) with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid arrays)
 *   - Typical flow (random values in range [-2, 2] plus special values)
 *   - Boundary checks (special floating‑point values: 0, -0, ±INF, NaN)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> Manual copy of `spec_value` into the first
 *                                 elements of the input array.
 *   - TEST_AF3_INIT_INPUT      -> Helper `fill_random()` fills the rest of
 *                                 the array with values from `ranges0`.
 *   - TEST_GEN_REF_AF3         -> Helper `generate_reference()` calls the
 *                                 scalar `qhmath_asin_f` for each element.
 *   - TEST_EXEC_PARAM_AF3      -> Explicit `InvalidInputs` test cases.
 *   - TEST_EXEC_ACC_AF3        -> `ValidInput` test compares vector output to
 *                                 reference using `EXPECT_NEAR`.
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhmath.h"   // assumes declaration of qhmath_asin_af and qhmath_asin_f

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

// In the original code `float_a8_t` is a vector‑friendly alias for float.
// For the purpose of the tests we treat it as a plain float.
//using float_a8_t = float;

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */
struct range0_t {
    float lo;
    float hi;
};

static const range0_t ranges0[] = {
    { -2.0f, 2.0f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

static const float spec_value[] = {
    0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN
};
static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helpers                                                       */
/* -------------------------------------------------------------------------- */
static void fill_random(float_a8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        // Cycle through the defined ranges for deterministic behaviour
        const range0_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (scalar asin)                                        */
/* -------------------------------------------------------------------------- */
static void generate_reference(const float_a8_t *input,
                               float_a8_t *ref,
                               uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        // qhmath_asin_f is the scalar reference implementation
        ref[i] = qhmath_asin_f(input[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixtures                                                              */
/* -------------------------------------------------------------------------- */
class AsinAFTest : public ::testing::Test {
protected:
    float_a8_t input[ARR_LEN];
    float_a8_t output[ARR_LEN];
    float_a8_t reference[ARR_LEN];

    void SetUp() override {
        // 1) Place the special values at the beginning of the input array
        for (size_t i = 0; i < NUM_SPEC_VALUE && i < ARR_LEN; ++i) {
            input[i] = spec_value[i];
        }
        // 2) Fill the remainder with random values in the defined range
        if (NUM_SPEC_VALUE < ARR_LEN) {
            fill_random(input + NUM_SPEC_VALUE, ARR_LEN - NUM_SPEC_VALUE);
        }
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests                                                        */
/* -------------------------------------------------------------------------- */
TEST_F(AsinAFTest, InvalidInputs) {

  // 1) Zero length with valid pointers
  EXPECT_EQ(qhmath_asin_af(input, output, 0), -1);
  // 2) Null output, valid input, valid length
  EXPECT_EQ(qhmath_asin_af(input, nullptr, ARR_LEN), -1);
  // 3) Null output, valid input, zero length
  EXPECT_EQ(qhmath_asin_af(input, nullptr, 0), -1);
  // 4) Null input, valid output, valid length
  EXPECT_EQ(qhmath_asin_af(nullptr, output, ARR_LEN), -1);
  // 5) Null input, valid output, zero length
  EXPECT_EQ(qhmath_asin_af(nullptr, output, 0), -1);
  // 6) Both null, valid length
  EXPECT_EQ(qhmath_asin_af(nullptr, nullptr, ARR_LEN), -1);
  // 7) Both null, zero length
  EXPECT_EQ(qhmath_asin_af(nullptr, nullptr, 0), -1);
 
}

/* -------------------------------------------------------------------------- */
/* Valid‑input / accuracy test                                               */
/* -------------------------------------------------------------------------- */
TEST_F(AsinAFTest, ValidInput) {
    // Generate reference results using the scalar implementation
    generate_reference(input, reference, ARR_LEN);

    // Execute the vectorized function
    int ret = qhmath_asin_af(input, output, ARR_LEN);
    EXPECT_EQ(ret, 0);

    // Compare each element; tolerance chosen to match typical fixed‑point
    // accuracy expectations for the library (0.0001f is safe for float).
    const float tolerance = 1e-4f;
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        // NaN comparisons: both should be NaN
        if (std::isnan(reference[i])) {
            EXPECT_TRUE(std::isnan(output[i]))
                << "output[" << i << "] is not NaN as expected";
        } else {
            EXPECT_NEAR(output[i], reference[i], tolerance)
                << "Mismatch at index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point                                                            */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    // Seed the RNG for reproducibility; can be changed if needed.
    srand(0);
    return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
