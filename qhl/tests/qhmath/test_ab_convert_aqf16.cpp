/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_ab_convert_aqf16.cpp
 @brief     Accuracy test for qhmath_hvx_ab_convert_aqf16(vector) function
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
#endif

#ifndef ARR_LEN
#define ARR_LEN 1000
#endif

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_aqf16_convert_ab_ref(int8_t *x, qf16_t *qy, uint32_t npoints)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_aqf16_convert_ab_ref(x, qy, npoints);
#else
    return 0;
#endif
}

int32_t qhl_ab_convert_aqf16_ref(qf16_t *qy, int8_t *x, uint32_t npoints)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_ab_convert_aqf16_ref(qy, x, npoints);
#else
    return 0;
#endif
}

int32_t qhl_ab_convert_aqf16(qf16_t *x, int8_t *qy, uint32_t n)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_ab_convert_aqf16(x, qy, n);
#else
    return 0;
#endif
}

int32_t qhl_cmp_b(int8_t *manta, int8_t *mantb, int n, int TOL)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_cmp_b(manta, mantb, n, TOL);
#else
    return 0;
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// global test arrays
static int8_t input_raw[ARR_LEN] __attribute__((aligned(128)));
static qf16_t input_qf16[ARR_LEN] __attribute__((aligned(128)));
static int8_t output[ARR_LEN] __attribute__((aligned(128)));
static int8_t ref[ARR_LEN] __attribute__((aligned(128)));

// Random input generator (int8 → used to build qf16 input)
static void fill_random_input(int8_t *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        // mimic reference pattern (-1024 to 1023 cycling, truncated to int8)
        static int k = -1024;
        arr[i] = static_cast<int8_t>(k++);
        if (k == 1024) {
            k = -1024;
        }
    }
}

// Generate qf16 input from int8 (using reference conversion)
static void generate_qf16_input(int8_t *in,
                                qf16_t *out,
                                size_t len) {
    qhl_aqf16_convert_ab_ref(in, out, len);
}

// Reference output generator (qf16 → int8)
static void generate_ref_output(qf16_t *in,
                                int8_t *out,
                                size_t len) {
    qhl_ab_convert_aqf16_ref(in, out, len);
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(ABConvertAQF16_HVXTest, InvalidInputs) {
    fill_random_input(input_raw, ARR_LEN);
    generate_qf16_input(input_raw, input_qf16, ARR_LEN);

    EXPECT_EQ(qhl_ab_convert_aqf16(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_ab_convert_aqf16(input_qf16, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_ab_convert_aqf16(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_ab_convert_aqf16(input_qf16, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(ABConvertAQF16_HVXTest, ValidInputs) {
    std::fill(input_raw, input_raw + ARR_LEN, 0);
    std::fill(input_qf16, input_qf16 + ARR_LEN, (qf16_t)0);
    std::fill(output, output + ARR_LEN, 0);
    std::fill(ref, ref + ARR_LEN, 0);

    fill_random_input(input_raw, ARR_LEN);
    generate_qf16_input(input_raw, input_qf16, ARR_LEN);
    generate_ref_output(input_qf16, ref, ARR_LEN);

    EXPECT_EQ(qhl_ab_convert_aqf16(input_qf16, output, ARR_LEN), 0);

    // Bit-accurate comparison using SDK helper
    int cmp = qhl_cmp_b(ref, output, ARR_LEN, 1);

    // cmp returns 0 for match, non-zero for mismatch
    EXPECT_EQ(cmp, 0)
        << "Mismatch detected in qf16 -> int8 conversion";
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
    std::cout << "No scalar kernel supported for qhl_ab_convert_aqf16\n";
    return 0;
#endif
}
