/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_aqf16_convert_aqf32.cpp
 @brief     Accuracy test for qhmath_hvx_aqf16_convert_aqf32(vector) function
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

#define PAD 64

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_aqf32_convert_aw(int32_t *x, qf32_t *qy, uint32_t npoints)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_aqf32_convert_aw(x, qy, npoints);
#else
    return 0;
#endif
}

int32_t qhl_aqf16_convert_aqf32(qf32_t *x, qf16_t *qy, uint32_t npoints)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_aqf16_convert_aqf32(x, qy, npoints);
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

static int32_t input_raw[ARR_LEN + PAD]  __attribute__((aligned(128)));
static qf32_t input_qf32[ARR_LEN + PAD] __attribute__((aligned(128)));
static qf16_t output[ARR_LEN + PAD]     __attribute__((aligned(128)));
static qf16_t qf16_buf[ARR_LEN + PAD]    __attribute__((aligned(128)));
static qf32_t back_qf32[ARR_LEN + PAD]   __attribute__((aligned(128)));

static void fill_random_input(int32_t *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        arr[i] = static_cast<int32_t>((i % 1024) - 512);
    }
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(AQF16ConvertAQF32_HVXTest, InvalidInputs) {
    fill_random_input(input_raw, ARR_LEN);

    EXPECT_EQ(qhl_aqf32_convert_aw(input_raw, input_qf32, ARR_LEN), 0);

    EXPECT_EQ(qhl_aqf16_convert_aqf32(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf16_convert_aqf32(input_qf32, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf16_convert_aqf32(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf16_convert_aqf32(input_qf32, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(AQF16ConvertAQF32_HVXTest, ValidInputs) {
    std::fill(input_raw, input_raw + ARR_LEN + PAD, 0);
    std::fill(input_qf32, input_qf32 + ARR_LEN + PAD, (qf32_t)0);
    std::fill(qf16_buf, qf16_buf + ARR_LEN + PAD, (qf16_t)0);
    std::fill(back_qf32, back_qf32 + ARR_LEN + PAD, (qf32_t)0);

    fill_random_input(input_raw, ARR_LEN);

    // Step 1: int32 → qf32
    EXPECT_EQ(qhl_aqf32_convert_aw(input_raw, input_qf32, ARR_LEN), 0);

    // Step 2: qf32 → qf16
    EXPECT_EQ(qhl_aqf16_convert_aqf32(input_qf32, qf16_buf, ARR_LEN), 0);

    // Step 3: qf16 → qf32 (inverse)
    EXPECT_EQ(qhl_aqf32_convert_aqf16(qf16_buf, back_qf32, ARR_LEN), 0);

    // Step 4: compare in qf32 domain
    float cmp_score = qhl_cmp_qf32(input_qf32, back_qf32, ARR_LEN);

    EXPECT_GE(cmp_score, 10.0f)
        << "Round-trip comparison too low: " << cmp_score;
}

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
    std::cout << "No scalar kernel supported for qhl_aqf16_convert_aqf32\n";
    return 0;
#endif
}
