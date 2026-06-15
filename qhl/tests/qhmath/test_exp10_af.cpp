#if RUN_ON_HVX == 1

/**
 *=============================================================================
 * @file
 *   test_exp10_af.cpp
 *
 * @brief
 *   Minimal GTest wrapper for qhmath_hvx_exp10_af (legacy preserved)
 *
 *=============================================================================
 */

#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern "C" {
#include "qhmath_hvx.h"
#include <math.h>
#include "qhblas_test.h"
}

/*--------------------------------------------------------------------------*/

#ifndef ARR_LEN
#define ARR_LEN 256
#endif

static range_float_t ranges0[] =
{
  {-5.0f, 0.0f},
  { 0.0f, 5.0f}
};

#define RANGE_CNT0 (sizeof(ranges0)/sizeof(*ranges0))

static float input_arr[ARR_LEN];
static float output[ARR_LEN];
static float ref_output[ARR_LEN];

/*--------------------------------------------------------------------------*/
/* Reference */
/*--------------------------------------------------------------------------*/

static inline void generate_ref_output(uint32_t size)
{
  for (uint32_t i = 0; i < size; ++i)
  {
    ref_output[i] = exp10f(input_arr[i]);
  }
}

/*--------------------------------------------------------------------------*/
/* ✅ Invalid input test (manual replacement of macro) */
/*--------------------------------------------------------------------------*/

TEST(Exp10Af, InvalidInputs)
{
  EXPECT_EQ(qhmath_hvx_exp10_af(input_arr, output, 0), -1);
  EXPECT_EQ(qhmath_hvx_exp10_af(input_arr, NULL, ARR_LEN), -1);
  EXPECT_EQ(qhmath_hvx_exp10_af(input_arr, NULL, 0), -1);
  EXPECT_EQ(qhmath_hvx_exp10_af(NULL, output, ARR_LEN), -1);
  EXPECT_EQ(qhmath_hvx_exp10_af(NULL, output, 0), -1);
  EXPECT_EQ(qhmath_hvx_exp10_af(NULL, NULL, ARR_LEN), -1);
  EXPECT_EQ(qhmath_hvx_exp10_af(NULL, NULL, 0), -1);
}

/*--------------------------------------------------------------------------*/
/* ✅ Accuracy test (FULL legacy behavior preserved) */
/*--------------------------------------------------------------------------*/

TEST(Exp10Af, Accuracy)
{
  uint32_t pass = 0;
  uint32_t fail = 0;
  float tolerance = 1.0f;

  INIT_INPUT_FLOAT(input_arr, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);

  generate_ref_output(ARR_LEN);

  for (uint32_t len = 1; len <= ARR_LEN; ++len)
  {
    memset(output, 0, sizeof(output));

    qhmath_hvx_exp10_af(input_arr, output, len);

    for (uint32_t j = 0; j < len; ++j)
    {
      float error = ref_output[j] - output[j];
      if (error < 0) error = -error;

      if (error > tolerance)
      {
        printf("Error:\tx=%.7f out=%.7f ref=%.7f len=%u idx=%u\n",
               input_arr[j],
               output[j],
               ref_output[j],
               len, j);
        ++fail;
      }
      else
      {
        ++pass;
      }
    }
  }

  printf("%s (%u passed, %u failed)\n",
         (fail == 0) ? "PASSED" : "FAILED",
         pass, fail);

  EXPECT_EQ(fail, 0) << "Failures detected: " << fail;
}

/*--------------------------------------------------------------------------*/

int main(int argc, char** argv)
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#else

#include <gtest/gtest.h>
#include <stdio.h>

TEST(UnsupportedArch, Runs)
{
  printf("HVX float is not supported for this architecture.\n");
  SUCCEED();
}

int main(int argc, char** argv)
{
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#endif

#else

/**
 * GoogleTest Migration Notes for test_exp10_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_exp10_af (vector exponential base‑10) with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges across four intervals)
 *   - Boundary checks (special values: 0, -0, ±INF, NaN)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL      -> Manual initialization of first N elements
 *                                   with values from spec_value[]
 *   - TEST_AF3_INIT_INPUT        -> fill_random() helper using ranges0[]
 *   - TEST_GEN_REF_AF3(qhmath_exp10_f) -> generate_ref() calling scalar qhmath_exp10_f()
 *   - TEST_EXEC_PARAM_AF3 / TEST_EXEC_ACC_AF3 -> Direct calls to qhmath_exp10_af()
 *   - Test data tables            -> Explicit TEST cases (InvalidInputs, ValidInput)
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhmath.h"

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range0_t {
    float lo;
    float hi;
};

static const range0_t ranges0[] = {
    { -200.0f, -38.5f },
    { -38.5f,   0.0f },
    {  0.0f,  38.5f },
    { 38.5f, 200.0f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

static const float spec_value[] = {
    0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN
};

static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors TEST_AF3_INIT_INPUT)                           */
/* -------------------------------------------------------------------------- */
static void fill_random(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range0_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors TEST_GEN_REF_AF3)                            */
/* -------------------------------------------------------------------------- */
static void generate_ref(const float *input, float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        // scalar version returns the value directly
        ref[i] = qhmath_exp10_f(input[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture for sharing buffers                                            */
/* -------------------------------------------------------------------------- */
class Exp10AFTest : public ::testing::Test {
protected:
    float input[ARR_LEN];
    float output[ARR_LEN];
    float reference[ARR_LEN];

    void SetUp() override {
        // Fill the whole array with random values (typical flow)
        fill_random(input, ARR_LEN);
        // Overwrite the first NUM_SPEC_VALUE elements with the special values
        for (size_t i = 0; i < NUM_SPEC_VALUE && i < ARR_LEN; ++i) {
            input[i] = spec_value[i];
        }
        // Generate reference results for the entire buffer
        generate_ref(input, reference, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid input tests (mirrors test_data[] with expect_res == -1)            */
/* -------------------------------------------------------------------------- */
TEST_F(Exp10AFTest, InvalidInputs) {
    // 1) valid input, nullptr output
    EXPECT_EQ(qhmath_exp10_af(input, nullptr, ARR_LEN), -1);

    // 2) nullptr input, valid output
    EXPECT_EQ(qhmath_exp10_af(nullptr, output, ARR_LEN), -1);

    // 3) both nullptr
    EXPECT_EQ(qhmath_exp10_af(nullptr, nullptr, ARR_LEN), -1);

    // 4) zero length (both pointers valid)
    EXPECT_EQ(qhmath_exp10_af(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid input test with accuracy check (mirrors the positive case)          */
/* -------------------------------------------------------------------------- */
TEST_F(Exp10AFTest, ValidInput_Accuracy) {
    // Execute the vector function
    EXPECT_EQ(qhmath_exp10_af(input, output, ARR_LEN), 0);

    // Verify each element against the reference within a reasonable tolerance.
    // The original test used a tolerance of 0.1f (see sample wrapper); we keep it.
    const float tolerance = 0.1f;
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        float ref = reference[i];
        float out = output[i];

        if (std::isnan(ref)) {
            EXPECT_TRUE(std::isnan(out)) << "index " << i << ": expected NaN";
        } else if (std::isinf(ref)) {
            EXPECT_TRUE(std::isinf(out) && (std::signbit(ref) == std::signbit(out)))
                << "index " << i << ": expected " << ref;
        } else {
            EXPECT_NEAR(out, ref, tolerance) << "index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Entry point for standalone execution                                      */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
