/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_ah_convert_aqf32.cpp
 @brief     Accuracy test for qhmath_hvx_ah_convert_aqf32(vector) function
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
typedef uint32_t qf32_t;
#endif

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

#define PAD 64

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_aqf32_convert_ah(int16_t *x, qf32_t *qy, uint32_t npoints)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_aqf32_convert_ah(x, qy, npoints);
#else
    return 0;
#endif
}

int32_t qhl_ah_convert_aqf32(qf32_t *x, int16_t *qy, uint32_t n)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_ah_convert_aqf32(x, qy, n);
#else
    return 0;
#endif
}

/* -------------------------------------------------------------------------- */

static int16_t input_raw[ARR_LEN + PAD]   __attribute__((aligned(128)));
static qf32_t input_qf32[ARR_LEN + PAD]   __attribute__((aligned(128)));
static int16_t output[ARR_LEN + PAD]      __attribute__((aligned(128)));

static void fill_random_input(int16_t *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        arr[i] = static_cast<int16_t>((i % 1024) - 512);
    }
}

/* -------------------------------------------------------------------------- */

TEST(AHConvertAQF32_HVXTest, InvalidInputs) {
    fill_random_input(input_raw, ARR_LEN);

    EXPECT_EQ(qhl_aqf32_convert_ah(input_raw, input_qf32, ARR_LEN), 0);

    EXPECT_EQ(qhl_ah_convert_aqf32(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_ah_convert_aqf32(input_qf32, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_ah_convert_aqf32(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_ah_convert_aqf32(input_qf32, output, 0), -1);
}

/* -------------------------------------------------------------------------- */

TEST(AHConvertAQF32_HVXTest, ValidInputs) {
    std::fill(input_raw, input_raw + ARR_LEN + PAD, 0);
    std::fill(input_qf32, input_qf32 + ARR_LEN + PAD, (qf32_t)0);
    std::fill(output, output + ARR_LEN + PAD, 0);

    fill_random_input(input_raw, ARR_LEN);

    EXPECT_EQ(qhl_aqf32_convert_ah(input_raw, input_qf32, ARR_LEN), 0);
    EXPECT_EQ(qhl_ah_convert_aqf32(input_qf32, output, ARR_LEN), 0);

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], input_raw[i])
            << "Mismatch at index " << i
            << " Input " << input_raw[i]
            << " Output " << output[i];
    }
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
    std::cout << "No scalar kernel supported for qhl_ah_convert_aqf32\n";
    return 0;
#endif
}
