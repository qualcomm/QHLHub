#if RUN_ON_HVX == 1

/**=============================================================================
@file
    test_div_af.c

@brief
    Accuracy test for qhmath_hvx_div_af function

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#if __HEXAGON_ARCH__ >= 68

#include <stdio.h>
#include <stdlib.h>

#include "qhmath_hvx.h"
#include "qhblas_test.h"

static range_float_t ranges0[] =
{
    { -100.0f, -1.0f   },
    { -1.0f,   -0.0f   },
    {  0.0f,    1.0f   },
    {  1.0f,    100.0f },
    { -50.0f,  -0.0f   },
    {  0.0f,    50.0f  },
    {  0.0f,    5.0f   },
    {  5.0f,    20.0f  }
};

static range_float_t ranges1[] =
{
    { -100.0f, -1.0f   },
    { -1.0f,   -0.0f   },
    {  0.0f,    1.0f   },
    {  1.0f,    100.0f },
    {  50.0f,   0.0f   },
    { -0.0f,   -50.0f  },
    {  5.0f,    20.0f  },
    {  0.0f,    5.0f   }
};

static float n_arr[ARR_LEN];
static float d_arr[ARR_LEN];
static float output[ARR_LEN];
static float ref_output[ARR_LEN];

#define RANGE_CNT0     (sizeof(ranges0)/sizeof(*ranges0))
#define RANGE_CNT1     (sizeof(ranges1)/sizeof(*ranges1))

inline static void generate_ref_output(uint32_t size)
{
    for (uint32_t i = 0; i < size; ++i)
    {
        ref_output[i] = n_arr[i]/d_arr[i];
    }
}

int main(void)
{
    uint32_t pass = 0;
    uint32_t fail = 0;
    float tolerance = 0.1;
    float error;

    printf("Test for qhmath_hvx_div_af function:\n");

    INIT_INPUT_FLOAT(n_arr, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX)
    INIT_INPUT_FLOAT(d_arr, ARR_LEN, ranges1, RANGE_CNT1, RAND_MAX)

    generate_ref_output(ARR_LEN);

    for (uint32_t i = 1; i <= ARR_LEN; ++i)
    {
        memset(output, 0, sizeof(float)*ARR_LEN);
        qhmath_hvx_div_af(n_arr, d_arr, output, i);

        for (uint32_t j = 0; j < i; ++j)
        {
            error = (float)ref_output[j] - (float)output[j];
            if (error < 0)
                error = -error;

            if (error > tolerance)
            {
                printf("Error:\tin = %.7f %.7f | qhmath_hvx_div_af = %.7f "
                       "| OK = %.7f | vector length = %lu | iter = %lu\n",
                       n_arr[j], d_arr[j], output[j], ref_output[j], i, j);
                ++fail;
            }
            else
            {
                ++pass;
            }
        }
    }

    printf("%s ", (fail == 0) ? "PASSED" : "FAILED");
    printf("(%lu tests passed, %lu failed)\n", pass, fail);

    return 0;
}

#else /* __HEXAGON_ARCH__ >= 68 */
#include <stdio.h>
int main()
{
    printf("HVX float is not supported for this architecture.\n");
    return 0;
}
#endif /* __HEXAGON_ARCH__ >= 68 */

#else

/**
 * GoogleTest Migration Notes for test_div_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_div_af (vector division) with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges, special values)
 *   - Boundary checks (INF, -INF, NaN, zero)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF4_INIT_SPEC_VAL   -> Manual insertion of special values into the first
 *                                 elements of the input arrays.
 *   - TEST_AF4_INIT_INPUT      -> fill_random() helper that populates arrays with
 *                                 values from defined ranges.
 *   - TEST_GEN_REF_AF4         -> generate_ref_output() computes element‑wise scalar
 *                                 division using qhmath_div_f (the reference scalar API).
 *   - TEST_EXEC_PARAM_AF4 /    -> Direct calls to qhmath_div_af inside TEST cases.
 *     TEST_EXEC_ACC_AF4
 *   - Test data tables          -> Inlined as explicit EXPECT_EQ / EXPECT_NEAR checks.
 */

#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <cmath>
#include "gtest/gtest.h"
#include "qhmath.h"          // Header that declares qhmath_div_af and qhmath_div_f

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

typedef struct {
    float lo;
    float hi;
} range_t;

/* The original test used identical ranges for both inputs; we keep a single array. */
static const range_t ranges[] = {
    { -1e+3f, 1e+3f }
};

static const size_t RANGE_CNT = sizeof(ranges) / sizeof(ranges[0]);

/* Special values that must appear at the beginning of the input vectors. */
static const float spec_value[] = {
    0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN
};

/* -------------------------------------------------------------------------- */
/* Helper functions                                                          */
/* -------------------------------------------------------------------------- */

/* Fill an array with pseudo‑random values taken from the defined ranges. */
static void fill_random(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % RANGE_CNT];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* Insert the special values into the first N elements of an array. */
static void insert_special_values(float *arr, size_t count) {
    size_t limit = std::min(count, sizeof(spec_value) / sizeof(spec_value[0]));
    for (size_t i = 0; i < limit; ++i) {
        arr[i] = spec_value[i];
    }
}

/* Generate reference output using the scalar (non‑vector) API. */
static void generate_ref_output(const float *in1, const float *in2,
                                float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        // qhmath_div_f returns the division result; it does not set an error code.
        // For consistency with the original reference macro we simply perform
        // the division using the scalar API.
        ref[i] = qhmath_div_f(in1[i], in2[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Test cases                                                                */
/* -------------------------------------------------------------------------- */

/* Test invalid input combinations – all should return -1. */
TEST(DivAF, InvalidInputs) {
    float in1[ARR_LEN];
    float in2[ARR_LEN];
    float out[ARR_LEN];

    fill_random(in1, ARR_LEN);
    fill_random(in2, ARR_LEN);
    fill_random(out, ARR_LEN);   // content irrelevant for invalid cases

    // 1. Null output pointer
    EXPECT_EQ(qhmath_div_af(in1, in2, nullptr, ARR_LEN), -1);

    // 2. Null first input pointer
    EXPECT_EQ(qhmath_div_af(nullptr, in2, out, ARR_LEN), -1);

    // 3. Null second input pointer
    EXPECT_EQ(qhmath_div_af(in1, nullptr, out, ARR_LEN), -1);

    // 4. Zero length (valid pointers but length == 0)
    EXPECT_EQ(qhmath_div_af(in1, in2, out, 0), -1);

    // 5. Combination of null pointers and zero length
    EXPECT_EQ(qhmath_div_af(nullptr, nullptr, nullptr, 0), -1);
}

/* Test a valid scenario – compare vector result against scalar reference. */
TEST(DivAF, ValidInput) {
    float in1[ARR_LEN];
    float in2[ARR_LEN];
    float out[ARR_LEN];
    float ref[ARR_LEN];

    /* Populate arrays with random data and ensure the first few elements are
       special values to hit edge cases (INF, NaN, zero, etc.). */
    fill_random(in1, ARR_LEN);
    fill_random(in2, ARR_LEN);
    insert_special_values(in1, sizeof(spec_value) / sizeof(spec_value[0]));
    insert_special_values(in2, sizeof(spec_value) / sizeof(spec_value[0]));

    /* Generate reference using the scalar API. */
    generate_ref_output(in1, in2, ref, ARR_LEN);

    /* Execute the vectorized function. */
    EXPECT_EQ(qhmath_div_af(in1, in2, out, ARR_LEN), 0);

    /* Verify each element is within an acceptable tolerance.
       The original test used a generic accuracy macro; we choose 1e-5 as a
       reasonable default for float division. */
    const float tolerance = 1e-5f;
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        // NaN comparisons: both reference and output should be NaN.
        if (std::isnan(ref[i])) {
            EXPECT_TRUE(std::isnan(out[i])) << "Index " << i << ": expected NaN";
        } else {
            EXPECT_NEAR(out[i], ref[i], tolerance) << "Index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point                                                            */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
