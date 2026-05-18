// GTest wrapper for qhdsp_hvx_bkfir_ah accuracy (int16).
// Minimal changes from original C test: same headers, ranges, helper bkfir(), macros.
// Source basis: test_bkfir_ah.c (QTI internal).  (Preserves INIT_INPUT_INT16, alignment, loops.)
#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <hexagon_types.h>
#include "qhdsp_hvx.h"
#include "qhl_common.h"

// If ARR_LEN is not provided by headers, define it here (kept at 4096 to match the aw test style).
#ifndef ARR_LEN
#define ARR_LEN 4096
#endif


// Same ranges and buffers as the original C test (int16)
static range_int16_t ranges0[] = {
    { -1000, -100 },
    {  -100,  100 },
    {   100, 1000 }
};
#define MAX_TAPS_SIZE (1024)
#define RANGE_CNT0 (sizeof(ranges0)/sizeof(*ranges0))

// 128B-aligned buffers (as in the original)
static int16_t __attribute__((aligned(128))) input [ARR_LEN + MAX_TAPS_SIZE];
static int16_t __attribute__((aligned(128))) coeffs[MAX_TAPS_SIZE];
static int16_t __attribute__((aligned(128))) output[ARR_LEN];
static int16_t ref_output[ARR_LEN];

// Original reference implementation (kept verbatim)
#define mult_r(x, y) Q6_R_asrh_R(Q6_R_mpy_RlRl_s1_rnd_sat(x, y))
static void bkfir(int16_t *xin, int16_t *coefs, uint32_t taps, uint32_t length, int16_t *yout)
{
    for (uint32_t i = 0; i < length; ++i) {
        int32_t sum = 0;
        for (uint32_t j = 0; j < taps; ++j) {
            sum += coefs[j] * xin[i + j];
        }
        yout[i] = Q6_R_sath_R(Q6_P_asr_PR(sum, 15));
    }
}

TEST(BKFIR_AH, Accuracy_Int16_AllTapBlocks)
{
    // Match the original initialization
    INIT_INPUT_INT16(input,  ARR_LEN + MAX_TAPS_SIZE, ranges0, RANGE_CNT0, RAND_MAX);
    INIT_INPUT_INT16(coeffs, ARR_LEN,                 ranges0, RANGE_CNT0, RAND_MAX);

    const uint32_t out_len = ARR_LEN - 32 + 1; // same truncation as in original
    uint32_t pass = 0, fail = 0;

    for (uint32_t taps = 64; taps <= MAX_TAPS_SIZE; taps += 64) {
        int32_t failed = 0;
        memset(output, 0, sizeof(output));

        // Reference and DUT (sizes exactly like the C harness)
        bkfir(input, coeffs, taps, out_len, ref_output);
        qhdsp_hvx_bkfir_ah(input, coeffs, taps, out_len, output);

        // Element-wise exact match (int16)
        for (uint32_t j = 0; j < out_len; ++j) {
            if (ref_output[j] != output[j]) {
                failed = 1;
                // Keep the same helpful fields in the message
                ADD_FAILURE() << "Mismatch at j=" << j
                              << " taps=" << taps
                              << " out_len=" << out_len
                              << " got=" << output[j]
                              << " ref=" << ref_output[j]
                              << " input[j]=" << input[j];
                break; // stop early for this taps value to avoid flooding
            }
        }

        fail += failed;
        pass += !failed;
    }

    // Final assertion summary (equivalent to PASSED/FAILED print)
    EXPECT_EQ(fail, 0u) << "Some tap configurations failed. Passed=" << pass << " Failed=" << fail;
}

// Minimal GTest runner
int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}