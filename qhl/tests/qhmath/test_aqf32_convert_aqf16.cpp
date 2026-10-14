/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_aqf32_convert_aqf16.cpp
 @brief     Accuracy test for qhmath_hvx_aqf32_convert_aqf16(vector) function
 =============================================================================**/

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
#include "hexagon_protos.h"
#include "hexagon_types.h"
#if (RUN_ON_HVX==1)
    #include "qhmath_hvx.h"
    #include "qhmath_hvx_cvt.h"
#else
    typedef uint16_t qf16_t;
    typedef uint32_t qf32_t;
#endif

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_aqf16_convert_aw_ref(int32_t *x, qf16_t *qy, uint32_t npoints)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_aqf16_convert_aw_ref(x, qy, npoints);
#else
    return 0;
#endif
}

int32_t qhl_aqf32_convert_aw_ref(int32_t *x, qf32_t *qy, uint32_t npoints)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_aqf32_convert_aw_ref(x, qy, npoints);
#else
    return 0;
#endif
}

int32_t qhl_aqf32_convert_aqf16(qf16_t *x, qf32_t *qy, uint32_t npoints)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_aqf32_convert_aqf16(x, qy, npoints);
#else
    return 0;
#endif
}

float qhl_cmp_qf32(qf32_t *manta, qf32_t *mantb, int n)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_cmp_qf32(manta, mantb, n);
#else
    return 0;
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// global test arrays
static int32_t input_raw[ARR_LEN] __attribute__((aligned(128)));
static qf16_t input_qf16[ARR_LEN] __attribute__((aligned(128)));
static qf32_t output[ARR_LEN] __attribute__((aligned(128)));
static qf32_t ref[ARR_LEN] __attribute__((aligned(128)));

// Random base input generator (int32 -> used to build qf16/qf32)
static void fill_random_input(int32_t *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        // mimic reference pattern (-512 to 511 cycling)
        static int k = -512;
        arr[i] = k++;
        if (k == 512) {
            k = -512;
        }
    }
}

// Generate qf16 input using reference conversion
static void generate_qf16_input(int32_t *in,
                                qf16_t *out,
                                size_t len) {
    qhl_aqf16_convert_aw_ref(in, out, len);
}

// Generate qf32 reference directly from int32
static void generate_qf32_ref(int32_t *in,
                              qf32_t *out,
                              size_t len) {
    qhl_aqf32_convert_aw_ref(in, out, len);
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(AQF32ConvertAQF16_HVXTest, InvalidInputs) {
    fill_random_input(input_raw, ARR_LEN);
    generate_qf16_input(input_raw, input_qf16, ARR_LEN);

    EXPECT_EQ(qhl_aqf32_convert_aqf16(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf32_convert_aqf16(input_qf16, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf32_convert_aqf16(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf32_convert_aqf16(input_qf16, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(AQF32ConvertAQF16_HVXTest, ValidInputs) {
    std::fill(input_raw, input_raw + ARR_LEN, 0);
    std::fill(input_qf16, input_qf16 + ARR_LEN, (qf16_t)0);
    std::fill(output, output + ARR_LEN, (qf32_t)0);
    std::fill(ref, ref + ARR_LEN, (qf32_t)0);

    fill_random_input(input_raw, ARR_LEN);

    // Build qf16 input
    generate_qf16_input(input_raw, input_qf16, ARR_LEN);

    // Generate qf32 reference directly from original input
    generate_qf32_ref(input_raw, ref, ARR_LEN);

    EXPECT_EQ(qhl_aqf32_convert_aqf16(input_qf16, output, ARR_LEN), 0);

    // Compare qf32 outputs using SDK comparator
    float cmp_score = qhl_cmp_qf32(ref, output, ARR_LEN);

    // threshold from reference
    EXPECT_GE(cmp_score, 14.0f)
        << "Comparison score too low: " << cmp_score;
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
    std::cout << "No scalar kernel supported for qhl_aqf32_convert_aqf16\n";
    return 0;
#endif
}
