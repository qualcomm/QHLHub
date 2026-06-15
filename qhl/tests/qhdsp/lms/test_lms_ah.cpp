#if RUN_ON_HVX == 1
// GTest wrapper for qhdsp_hvx_lms_ah accuracy (int16).
// Minimal changes: same globals, ranges, reference LMS(), taps loop, and checks.
// Source basis: test_lms_ah.c
#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <hexagon_types.h>
#include <hexagon_cache.h>
#include "qhdsp_hvx.h"
#include "qhl_common.h"

// ---- Original globals and helpers ----
static range_int16_t ranges0[] = {
    { -1000, -100 },
    {  -100,  100 },
    {   100, 1000 }
};

static int16_t input[ARR_LEN];
static int16_t ydes[ARR_LEN];
static int16_t rate = 0x2666;
static int16_t __attribute__((aligned(128))) states[ARR_LEN];
static int16_t __attribute__((aligned(128))) coeffs[ARR_LEN];
static int16_t error[ARR_LEN];
static int16_t output[ARR_LEN];
static int16_t orig_coeffs[ARR_LEN];
static int16_t ref_states[ARR_LEN];
static int16_t ref_coeffs[ARR_LEN];
static int16_t ref_error[ARR_LEN];
static int16_t ref_output[ARR_LEN];

#define RANGE_CNT0 (sizeof(ranges0)/sizeof(*ranges0))
#define mult_r(x, y) Q6_R_asrh_R(Q6_R_mpy_RlRl_s1_rnd_sat(x, y))

static void lms(int16_t in, int16_t yd, int16_t rt, uint32_t taps,
                int16_t *st, int16_t *cf, int16_t *er, int16_t *out)
{
    int16_t o, e;
    int32_t sum;
    st[0] = in;
    sum = 0;
    for (uint32_t i = 0; i < taps; ++i) sum += cf[i] * st[i];
    o = Q6_R_sath_R(Q6_P_asr_PR(sum, 15));
    *out = o;
    e = Q6_R_sub_RlRl_sat(yd, o);
    *er = e;
    e = mult_r(e, rt);
    for (uint32_t i = 0; i < taps; ++i) cf[i] = Q6_R_add_RlRl_sat(cf[i], mult_r(e, st[i]));
    for (int32_t i = (int32_t)taps - 1; i > 0; --i) st[i] = st[i-1];
}

inline static void generate_ref_output(uint32_t taps)
{
    for (uint32_t i = 0; i < ARR_LEN; ++i)
        lms(input[i], ydes[i], rate, taps, ref_states, ref_coeffs, ref_error + i, ref_output + i);
}

TEST(LMS_AH, Accuracy_AllTaps)
{
    // Initialize randomized input, coeffs, desired signal
    INIT_INPUT_INT16(input,       ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);
    INIT_INPUT_INT16(orig_coeffs, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);
    INIT_INPUT_INT16(ydes,        ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);

    uint32_t pass = 0, fail = 0;

    // Sweep taps: 64..ARR_LEN
    for (uint32_t taps = 64; taps <= ARR_LEN; ++taps) {
        bool failed = false;

        // Clear buffers
        memset(states,     0, sizeof(int16_t) * taps);
        memset(output,     0, sizeof(int16_t) * ARR_LEN);
        memset(error,      0, sizeof(int16_t) * ARR_LEN);
        memset(ref_states, 0, sizeof(int16_t) * taps);

        // Copy coeffs
        memcpy(coeffs,     orig_coeffs, sizeof(int16_t) * taps);
        memcpy(ref_coeffs, orig_coeffs, sizeof(int16_t) * taps);

        // Reference + DUT
        generate_ref_output(taps);
        qhdsp_hvx_lms_ah(input, ydes, rate, taps, states, coeffs, error, output, ARR_LEN);

        // Compare error and output
        for (uint32_t j = 0; j < ARR_LEN; ++j) {
            if (ref_error[j] != error[j]) {
                failed = true;
                ADD_FAILURE() << "Error buf mismatch @j=" << j
                              << " taps=" << taps
                              << " got=" << error[j]
                              << " ref=" << ref_error[j];
                break;
            }
            if (ref_output[j] != output[j]) {
                failed = true;
                ADD_FAILURE() << "Output buf mismatch @j=" << j
                              << " taps=" << taps
                              << " got=" << output[j]
                              << " ref=" << ref_output[j];
                break;
            }
        }

        // Compare states/coeffs (skip states[0] as in original)
        if (!failed) {
            for (uint32_t j = 0; j < taps; ++j) {
                if ((ref_states[j] != states[j]) && j != 0) {
                    failed = true;
                    ADD_FAILURE() << "State mismatch @j=" << j
                                  << " taps=" << taps
                                  << " got=" << states[j]
                                  << " ref=" << ref_states[j];
                    break;
                }
                if (ref_coeffs[j] != coeffs[j]) {
                    failed = true;
                    ADD_FAILURE() << "Coeff mismatch @j=" << j
                                  << " taps=" << taps
                                  << " got=" << coeffs[j]
                                  << " ref=" << ref_coeffs[j];
                    break;
                }
            }
        }

        fail += failed ? 1u : 0u;
        pass += failed ? 0u : 1u;
    }

    EXPECT_EQ(fail, 0u) << "Some taps failed. Passed=" << pass << " Failed=" << fail;
}

int main(int argc,char**argv)
{
	::testing::InitGoogleTest(&argc,argv);
	return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
