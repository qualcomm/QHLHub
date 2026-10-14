/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
#if RUN_ON_HVX == 1
// GTest wrapper for qhdsp_hvx_bkfir_aw accuracy (int32).
// Minimal changes from original C test: same headers, macros, ranges, helper bkfir(), etc.
// Source basis: test_bkfir_aw.c  (QTI internal)  [int reference bkfir(), mult(), INIT_INPUT_INT32, etc.]

#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <hexagon_types.h>
#include "qhdsp_hvx.h"
#include "qhl_common.h"

#undef  ARR_LEN
#define ARR_LEN 4096

// Same ranges and buffers as original
static range_int32_t ranges0[] = {
    { -800000,  -10000 },
    {  -10000,   -1000 },
    {   -1000,     1000 },
    {    1000,    10000 },
    {   10000,   800000 }
};
#define MAX_TAPS_SIZE (1024)
static int32_t __attribute__((aligned(128))) input [ARR_LEN + MAX_TAPS_SIZE];
static int32_t __attribute__((aligned(128))) coeffs[MAX_TAPS_SIZE];
static int32_t __attribute__((aligned(128))) output[ARR_LEN];
static int32_t ref_output[ARR_LEN];

#define RANGE_CNT0 (sizeof(ranges0)/sizeof(*ranges0))

// Same helper multiply + reference bkfir as original
static int32_t mult(int32_t x, int32_t y) {
    int32_t res = ((int64_t)x * (int64_t)y + 0x40000000) >> 31;
    return (res == 0x80000000 ? 0x7fffffff : res);
}
static void bkfir(int32_t *xin, int32_t *coefs, uint32_t taps, uint32_t length, int32_t *yout) {
    int32_t sum;
    for (uint32_t i = 0; i < length; ++i) {
        sum = 0;
        for (uint32_t j = 0; j < taps; ++j) sum += mult(coefs[j], xin[i + j]);
        yout[i] = sum;
    }
}

TEST(BKFIR_AW, Accuracy_Int32_AllTapBlocks)
{
    // Initialize randomized input and coeffs using the same macros/ranges
    INIT_INPUT_INT32(input,  ARR_LEN + MAX_TAPS_SIZE, ranges0, RANGE_CNT0, RAND_MAX);
    INIT_INPUT_INT32(coeffs, ARR_LEN,                 ranges0, RANGE_CNT0, RAND_MAX);

    uint32_t pass = 0, fail = 0;

    // Sweep taps: 64..1024 step 64 (as in original)
    for (uint32_t taps = 64; taps <= MAX_TAPS_SIZE; taps += 64) {
        int32_t failed = 0;
        memset(output, 0, sizeof(output));

        // Reference & DUT
        bkfir(input, coeffs, taps, ARR_LEN, ref_output);
        qhdsp_hvx_bkfir_aw(input, coeffs, taps, ARR_LEN, output);

        // Element-wise exact match (int32)
        for (uint32_t j = 0; j < ARR_LEN; ++j) {
            if (ref_output[j] != output[j]) {
                failed = 1;
                // Keep a helpful message for debugging (won't spam unless failure)
                ADD_FAILURE() << "Mismatch at j=" << j
                              << " taps=" << taps
                              << " got=" << output[j]
                              << " ref=" << ref_output[j];
                break; // minimal noise; stop on first mismatch for this taps
            }
        }

        fail += failed;
        pass += !failed;
    }

    // Final assertions (equivalent of PASSED/FAILED summary)
    EXPECT_EQ(fail, 0u) << "Some tap configurations failed. Passed=" << pass << " Failed=" << fail;
}

// Minimal GTest runner
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
