/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
 @file     test_auw_convert_aqf32.cpp
 @brief     Accuracy test for qhmath_hvx_auw_convert_aqf32(vector) function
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

/* -------------------------------------------------------------------------- */
/* Scalar helper wrapper APIs                                                 */
/* -------------------------------------------------------------------------- */

int32_t qhl_aqf32_convert_auw_ref(uint32_t *x, qf32_t *qy, uint32_t npoints)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_aqf32_convert_auw_ref(x, qy, npoints);
#else
    return 0;
#endif
}

int32_t qhl_auw_convert_aqf32_ref(qf32_t *x, uint32_t *qy, uint32_t n)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_auw_convert_aqf32_ref(x, qy, n);
#else
    return 0;
#endif
}

int32_t qhl_auw_convert_aqf32(qf32_t *x, uint32_t *qy, uint32_t n)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_auw_convert_aqf32(x, qy, n);
#else
    return 0;
#endif
}

int32_t qhl_cmp_uw(uint32_t *manta, uint32_t *mantb, int n, int TOL)
{
#if (RUN_ON_HVX==1)
    return qhmath_hvx_cmp_uw(manta, mantb, n, TOL);
#else
    return 0;
#endif
}

/* -------------------------------------------------------------------------- */
/* Helper functions                                                           */
/* -------------------------------------------------------------------------- */

// global test arrays
static uint32_t input_raw[ARR_LEN] __attribute__((aligned(128)));
static qf32_t input_qf32[ARR_LEN] __attribute__((aligned(128)));
static uint32_t output[ARR_LEN] __attribute__((aligned(128)));
static uint32_t ref[ARR_LEN] __attribute__((aligned(128)));

// Random input generator (uint32 → used to build qf32 input)
static void fill_random_input(uint32_t *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        // mimic reference-style randomness
        arr[i] = static_cast<uint32_t>((i << 6) ^ (rand() & 0xFFFF));
    }
}

// Generate qf32 input using reference conversion
static void generate_qf32_input(uint32_t *in,
                                qf32_t *out,
                                size_t len) {
    qhl_aqf32_convert_auw_ref(in, out, len);
}

// Reference output generator (qf32 → uint32)
static void generate_ref_output(qf32_t *in,
                                uint32_t *out,
                                size_t len) {
    qhl_auw_convert_aqf32_ref(in, out, len);
}

/* -------------------------------------------------------------------------- */
/* Invalid Input Test                                                         */
/* -------------------------------------------------------------------------- */

TEST(AUWConvertAQF32_HVXTest, InvalidInputs) {
    fill_random_input(input_raw, ARR_LEN);
    generate_qf32_input(input_raw, input_qf32, ARR_LEN);

    EXPECT_EQ(qhl_auw_convert_aqf32(nullptr, output, ARR_LEN), -1);
    EXPECT_EQ(qhl_auw_convert_aqf32(input_qf32, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_auw_convert_aqf32(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhl_auw_convert_aqf32(input_qf32, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */

TEST(AUWConvertAQF32_HVXTest, ValidInputs) {
    std::fill(input_raw, input_raw + ARR_LEN, 0);
    std::fill(input_qf32, input_qf32 + ARR_LEN, (qf32_t)0);
    std::fill(output, output + ARR_LEN, 0);
    std::fill(ref, ref + ARR_LEN, 0);

    fill_random_input(input_raw, ARR_LEN);
    generate_qf32_input(input_raw, input_qf32, ARR_LEN);
    generate_ref_output(input_qf32, ref, ARR_LEN);

    EXPECT_EQ(qhl_auw_convert_aqf32(input_qf32, output, ARR_LEN), 0);

    // Bit-accurate comparison using SDK helper
    int cmp = qhl_cmp_uw(ref, output, ARR_LEN, 1);

    // cmp == 0 => match
    EXPECT_EQ(cmp, 0)
        << "Mismatch detected in qf32 -> uint32 conversion";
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
    std::cout << "No scalar kernel supported for qhl_auw_convert_aqf32\n";
    return 0;
#endif
}
