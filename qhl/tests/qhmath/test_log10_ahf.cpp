#if RUN_ON_HVX == 1

/**
 *=============================================================================
 * @file
 *   test_log10_ahf.cpp
 *
 * @brief
 *   Minimal GTest wrapper for qhmath_hvx_log10_ahf (legacy preserved)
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
#include "qhdsp_test_common.h"
}

/*--------------------------------------------------------------------------*/

#ifndef ARR_LEN
#define ARR_LEN 256
#endif

static range_float_t ranges0[] =
{
  {0.0f, 5.0f},
  {5.0f, 10.0f},
  {10.0f, 100.0f},
  {100.0f, 1000.0f},
  {1000.0f, 10000.0f},
};

#define RANGE_CNT0 (sizeof(ranges0)/sizeof(*ranges0))

static __fp16 input_arr[ARR_LEN];
static __fp16 output[ARR_LEN];
static __fp16 ref_output[ARR_LEN];

/*--------------------------------------------------------------------------*/
/* Reference */
/*--------------------------------------------------------------------------*/

static inline void generate_ref_output(uint32_t size)
{
  for (uint32_t i = 0; i < size; ++i)
  {
    ref_output[i] = (__fp16)log10f((float)input_arr[i]);
  }
}

/*--------------------------------------------------------------------------*/
/* ✅ Invalid input test (manual replacement for macro) */
/*--------------------------------------------------------------------------*/

TEST(Log10Ahf, InvalidInputs)
{
  EXPECT_EQ(qhmath_hvx_log10_ahf(input_arr, output, 0), -1);
  EXPECT_EQ(qhmath_hvx_log10_ahf(input_arr, NULL, ARR_LEN), -1);
  EXPECT_EQ(qhmath_hvx_log10_ahf(input_arr, NULL, 0), -1);
  EXPECT_EQ(qhmath_hvx_log10_ahf(NULL, output, ARR_LEN), -1);
  EXPECT_EQ(qhmath_hvx_log10_ahf(NULL, output, 0), -1);
  EXPECT_EQ(qhmath_hvx_log10_ahf(NULL, NULL, ARR_LEN), -1);
  EXPECT_EQ(qhmath_hvx_log10_ahf(NULL, NULL, 0), -1);
}

/*--------------------------------------------------------------------------*/
/* ✅ Accuracy test (FULL legacy preserved) */
/*--------------------------------------------------------------------------*/

TEST(Log10Ahf, Accuracy)
{
  uint32_t pass = 0;
  uint32_t fail = 0;
  float tolerance = 8.0f;

  /* Legacy input generation */
  INIT_INPUT_FLOAT16(input_arr, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);

  generate_ref_output(ARR_LEN);

  for (uint32_t len = 1; len <= ARR_LEN; ++len)
  {
    memset(output, 0, sizeof(output));

    int ret = qhmath_hvx_log10_ahf(input_arr, output, len);
    ASSERT_EQ(ret, 0) << "Error return at len=" << len;

    for (uint32_t j = 0; j < len; ++j)
    {
      float error = (float)ref_output[j] - (float)output[j];
      if (error < 0) error = -error;

      if (error > tolerance)
      {
        printf("Error:\tx=%.7f out=%.7f ref=%.7f len=%u idx=%u\n",
               (float)input_arr[j],
               (float)output[j],
               (float)ref_output[j],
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

  float snr = calculate_SNR_hf(output, ref_output, ARR_LEN);
  printf("Calculated SNR: %f\n", snr);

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
  printf("Not supported!\n");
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
