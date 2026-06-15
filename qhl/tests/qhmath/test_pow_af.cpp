#if RUN_ON_HVX == 1

/**
 *=============================================================================
 * @file
 *   test_pow_af.cpp
 *
 * @brief
 *   Minimal GTest wrapper for qhmath_hvx_pow_af (legacy preserved)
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
  { -5.0f, -1.0f },
  { -5.0f, -1.0f },
  { -1.0f, -0.0f },
  {  0.0f,  1.0f },
  {  1.0f,  5.0f },
  { -5.0f, -0.0f },
  {  0.0f,  5.0f },
  {  0.0f,  2.0f },
  {  2.0f,  5.0f }
};

static range_float_t ranges1[] =
{
  {  3.0f,  3.0f },
  { -5.0f, -1.0f },
  { -1.0f, -0.0f },
  {  0.0f,  1.0f },
  {  1.0f,  5.0f },
  {  0.0f,  5.0f },
  { -5.0f, -0.0f },
  {  2.0f,  5.0f },
  {  0.0f,  2.0f }
};

#define RANGE_CNT0 (sizeof(ranges0)/sizeof(*ranges0))
#define RANGE_CNT1 (sizeof(ranges1)/sizeof(*ranges1))

static float x_arr[ARR_LEN];
static float y_arr[ARR_LEN];
static float output[ARR_LEN];
static float ref_output[ARR_LEN];

/*--------------------------------------------------------------------------*/
/* Reference */
/*--------------------------------------------------------------------------*/

static inline void generate_ref_output(uint32_t size)
{
  for (uint32_t i = 0; i < size; ++i)
  {
    ref_output[i] = qhmath_pow_f(x_arr[i], y_arr[i]);
  }
}

/*--------------------------------------------------------------------------*/
/* ✅ Invalid test (pow_af generally doesn't error → just ensure no crash) */
/*--------------------------------------------------------------------------*/

TEST(PowAf, RunsWithoutCrash)
{
  qhmath_hvx_pow_af(nullptr, nullptr, nullptr, 0);
  SUCCEED();
}

/*--------------------------------------------------------------------------*/
/* ✅ Accuracy test (FULL legacy behavior restored) */
/*--------------------------------------------------------------------------*/

TEST(PowAf, Accuracy)
{
  uint32_t pass = 0;
  uint32_t fail = 0;
  float tolerance = 0.01f;

  INIT_INPUT_FLOAT(x_arr, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);
  INIT_INPUT_FLOAT(y_arr, ARR_LEN, ranges1, RANGE_CNT1, RAND_MAX);

  generate_ref_output(ARR_LEN);

  for (uint32_t len = 1; len <= ARR_LEN; ++len)
  {
    memset(output, 0, sizeof(output));

    qhmath_hvx_pow_af(x_arr, y_arr, output, len);

    for (uint32_t j = 0; j < len; ++j)
    {
      float error = ref_output[j] - output[j];
      if (error < 0) error = -error;

      if (error > tolerance)
      {
        printf("Error:\tx=%f y=%f out=%.7f ref=%.7f len=%u idx=%u\n",
               x_arr[j], y_arr[j],
               output[j], ref_output[j],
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

int main() { return 0; }

#endif // RUN_ON_HVX == 1
