#if RUN_ON_HVX == 1

/**
 *=============================================================================
 * @file
 *   test_pow_ahf.cpp
 *
 * @brief
 *   Minimal GTest wrapper for qhmath_hvx_pow_ahf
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
    { -5.0f, -1.0f },
    {  0.0f,  1.0f },
    {  1.0f,  5.0f },
    {  0.0f,  5.0f },
    {  0.0f,  2.0f },
    {  2.0f,  5.0f }
};

static range_float_t ranges1[] =
{
    {  3.0f,  3.0f },
    {  0.0f,  1.0f },
    {  1.0f,  5.0f },
    { -5.0f,  0.0f },
    {  2.0f,  5.0f },
    {  0.0f,  2.0f }
};

#define RANGE_CNT0 (sizeof(ranges0)/sizeof(*ranges0))
#define RANGE_CNT1 (sizeof(ranges1)/sizeof(*ranges1))

static __fp16 x_arr[ARR_LEN];
static __fp16 y_arr[ARR_LEN];
static __fp16 output[ARR_LEN];
static __fp16 ref_output[ARR_LEN];

/*--------------------------------------------------------------------------*/
/* Reference */
/*--------------------------------------------------------------------------*/

static inline void generate_ref_output(uint32_t size)
{
    for (uint32_t i = 0; i < size; ++i)
    {
        float val = qhmath_pow_f((float)x_arr[i], (float)y_arr[i]);
        ref_output[i] = (__fp16)val;
    }
}

/*--------------------------------------------------------------------------*/
/* Invalid input test (manual replacement, pow has no explicit invalid cases)*/
/*--------------------------------------------------------------------------*/
TEST(PowAhf, RunsWithoutCrash)
{
    qhmath_hvx_pow_ahf(nullptr, nullptr, nullptr, 0);
    SUCCEED();
}

/*--------------------------------------------------------------------------*/
/* Accuracy test */
/*--------------------------------------------------------------------------*/
TEST(PowAhf, Accuracy)
{
    uint32_t pass = 0;
    uint32_t fail = 0;
    float tolerance = 13.0f;

    INIT_INPUT_FLOAT16(x_arr, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);
    INIT_INPUT_FLOAT16(y_arr, ARR_LEN, ranges1, RANGE_CNT1, RAND_MAX);

    generate_ref_output(ARR_LEN);

    for (uint32_t len = 1; len <= ARR_LEN; ++len)
    {
        memset(output, 0, sizeof(output));

        qhmath_hvx_pow_ahf(x_arr, y_arr, output, len);

        for (uint32_t j = 0; j < len; ++j)
        {
            float err = fabsf((float)ref_output[j] - (float)output[j]);

            if (err > tolerance)
            {
                printf("Error:\tx=%.7f y=%.7f out=%.7f ref=%.7f len=%u idx=%u\n",
                       (float)x_arr[j],
                       (float)y_arr[j],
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
    printf("SNR: %f\n", snr);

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
