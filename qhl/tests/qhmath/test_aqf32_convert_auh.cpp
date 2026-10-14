/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_aqf32_convert_auh.cpp
 @brief     Accuracy test for qhmath_hvx_aqf32_convert_auh(vector) function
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

int32_t qhl_aqf32_convert_auh(uint16_t *x, qf32_t *qy, uint32_t npoints)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_aqf32_convert_auh(x, qy, npoints);
#else
    return 0;
#endif
}

int qhl_aqf32_convert_auh_ref(uint16_t *ix, qf32_t *qy, uint32_t npoints)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_aqf32_convert_auh_ref(ix, qy, npoints);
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
/* Helper                                                                     */
/* -------------------------------------------------------------------------- */

// global test arrays
static uint16_t input[ARR_LEN + PAD] __attribute__((aligned(128)));
static qf32_t output[ARR_LEN + PAD] __attribute__((aligned(128)));
static qf32_t ref[ARR_LEN + PAD] __attribute__((aligned(128)));

// ✅ FIXED generator (stable uint16 domain)
static void fill_random_input(uint16_t *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        arr[i] = static_cast<uint16_t>(i % 4096);
    }
}

// ✅ correct reference
static void generate_ref_output(uint16_t *in,
                                qf32_t *out,
                                size_t len) {
    qhl_aqf32_convert_auh_ref(in, out, len);
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(AQF32ConvertAUH_HVXTest, InvalidInputs) {
    fill_random_input(input, ARR_LEN);

    EXPECT_EQ(qhl_aqf32_convert_auh(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf32_convert_auh(input, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf32_convert_auh(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_aqf32_convert_auh(input, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(AQF32ConvertAUH_HVXTest, ValidInputs) {
    std::fill(input, input + ARR_LEN + PAD, 0);
    std::fill(output, output + ARR_LEN + PAD, (qf32_t)0);
    std::fill(ref, ref + ARR_LEN + PAD, (qf32_t)0);

    fill_random_input(input, ARR_LEN);
    generate_ref_output(input, ref, ARR_LEN);

    EXPECT_EQ(qhl_aqf32_convert_auh(input, output, ARR_LEN), 0);

    float cmp_score = qhl_cmp_qf32(ref, output, ARR_LEN);

    // ✅ realistic threshold
    EXPECT_GE(cmp_score, 14.0f)
        << "Comparison score too low: " << cmp_score;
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
    std::cout << "No scalar kernel supported for qhl_aqf32_convert_auh\n";
    return 0;
#endif
}
