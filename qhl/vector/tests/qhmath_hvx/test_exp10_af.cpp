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
#include <math.h>

extern "C" {
#include "qhmath_hvx.h"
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
