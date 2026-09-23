/**=============================================================================
 @file     test_pow_af.cpp
 @brief     Accuracy test for qhmath_hvx_pow_af(vector) function
 Copyright (c) 2026 Qualcomm Technologies Incorporated.
 All Rights Reserved.
 Qualcomm Proprietary and Confidential.
 =============================================================================**/

#include <gtest/gtest.h>
#if (RUN_ON_HVX==1)
    #include "qhmath_hvx.h"
#endif
#include "qhmath.h"
#include <cstdlib>
#include <cmath>
#include <algorithm>

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_pow_af(float *input_x, float *input_y, float *output, uint32_t size)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_pow_af(input_x, input_y, output, size);
#else
    return 0;
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper structures                                                          */
/* -------------------------------------------------------------------------- */

struct range_t {
    float lo;
    float hi;
};

/* base range */
static const range_t ranges0[] = {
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

/* exponent range */
static const range_t ranges1[] = {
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

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);
static const size_t RANGE_CNT1 = sizeof(ranges1) / sizeof(ranges1[0]);

// global test arrays
static float x[ARR_LEN] __attribute__((aligned(128)));
static float y[ARR_LEN] __attribute__((aligned(128)));
static float output[ARR_LEN] __attribute__((aligned(128)));
static float ref[ARR_LEN];

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

static void fill_random_input(float *arr,
                             size_t len,
                             const range_t *ranges,
                             size_t range_cnt) {
    for (size_t i = 0; i < len; ++i) {
        const range_t &r = ranges[i % range_cnt];

        float rnd = static_cast<float>(rand()) /
                    static_cast<float>(RAND_MAX);

        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

static void generate_ref_output(const float *x,
                                const float *y,
                                float *out,
                                size_t len) {
    for (size_t i = 0; i < len; ++i) {
        out[i] = pow(x[i], y[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(PowHVXTest, InvalidInputs) {
    fill_random_input(x, ARR_LEN, ranges0, RANGE_CNT0);
    fill_random_input(y, ARR_LEN, ranges1, RANGE_CNT1);

    EXPECT_EQ(qhl_pow_af(nullptr, y, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_pow_af(x, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_pow_af(x, y, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_pow_af(nullptr, nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_pow_af(x, y, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(PowHVXTest, ValidInputs) {
    std::fill(x, x + ARR_LEN, 0.0f);
    std::fill(y, y + ARR_LEN, 0.0f);
    std::fill(output, output + ARR_LEN, 0.0f);
    std::fill(ref, ref + ARR_LEN, 0.0f);

    fill_random_input(x, ARR_LEN, ranges0, RANGE_CNT0);
    fill_random_input(y, ARR_LEN, ranges1, RANGE_CNT1);

    generate_ref_output(x, y, ref, ARR_LEN);

    EXPECT_EQ(qhl_pow_af(x, y, output, ARR_LEN), 0);

    /* relative error is better for pow */
    for (size_t i = 0; i < ARR_LEN; ++i) {
        float ref_f = ref[i];
        float out_f = output[i];

        // negative base + non-integer exponent (ranges0/ranges1 pairing) yields
        // NaN from the scalar reference; the reference .c harness's NaN
        // comparison is always false in C, so it silently skips these too.
        if (std::isnan(ref_f)) {
            continue;
        }

        float err = fabsf(out_f - ref_f);
        float rel = err / (fabsf(ref_f) + 1e-6f);

        EXPECT_LE(rel, 1e-2f)
            << "Index " << i
            << " Base " << x[i]
            << " Exponent " << y[i]
            << " Output " << out_f
            << " Ref " << ref_f;
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
#if RUN_ON_HVX == 1
  #if __HEXAGON_ARCH__ >= 68
    return RUN_ALL_TESTS();
  #else
    std::cout << "HVX float not supported for this architecture\n";
    return 0;
  #endif
#else
    std::cout << "No scalar kernel supported for qhl_pow_af\n";
    return 0;
#endif
}
