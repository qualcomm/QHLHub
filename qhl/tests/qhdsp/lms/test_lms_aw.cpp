#if RUN_ON_HVX == 1
// GTest wrapper for qhdsp_hvx_lms_aw accuracy (int32).
// Minimal changes: identical logic, constants, reference LMS(), taps sweep.
// Source: test_lms_aw.c  (HEXAGON HVX, int32 LMS)

#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <hexagon_types.h>
#include <hexagon_cache.h>
#include "qhdsp_hvx.h"
#include "qhl_common.h"

// ---------------- Original globals ----------------
static range_int32_t ranges0[] = {
    { -800000, -10000 },
    { -10000,  -1000 },
    {  -1000,   1000 },
    {   1000,  10000 },
    {  10000, 800000 }
};

static int32_t input      [ARR_LEN];
static int32_t ydes       [ARR_LEN];
static int32_t rate = 0x26660000;

static int32_t __attribute__((aligned(128))) states [ARR_LEN];
static int32_t __attribute__((aligned(128))) coeffs [ARR_LEN];

static int32_t error      [ARR_LEN];
static int32_t output     [ARR_LEN];

static int32_t orig_coeffs[ARR_LEN];
static int32_t ref_states [ARR_LEN];
static int32_t ref_coeffs [ARR_LEN];
static int32_t ref_error  [ARR_LEN];
static int32_t ref_output [ARR_LEN];

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(*ranges0))

// ---------------- Original helper functions ----------------
static int32_t mult(int32_t x, int32_t y)
{
    int32_t res = (((int64_t)x * (int64_t)y) + 0x40000000) >> 31;
    return (res == 0x80000000 ? 0x7fffffff : res);
}

static void lms(int32_t in, int32_t yd, int32_t rate,
                uint32_t taps,
                int32_t *st, int32_t *cf,
                int32_t *er, int32_t *out)
{
    int32_t sum = 0;
    st[0] = in;
    for (uint32_t i = 0; i < taps; i++)
        sum += mult(cf[i], st[i]);

    int32_t o = sum;
    *out = o;

    int32_t e = Q6_R_sub_RR_sat(yd, o);
    *er = e;

    e = mult(e, rate);
    for (uint32_t i = 0; i < taps; i++)
        cf[i] = Q6_R_add_RR_sat(cf[i], mult(e, st[i]));

    for (int32_t i = taps - 1; i > 0; i--)
        st[i] = st[i - 1];
}

inline static void generate_ref_output(uint32_t taps)
{
    for (uint32_t i = 0; i < ARR_LEN; ++i)
        lms(input[i], ydes[i], rate, taps,
            ref_states, ref_coeffs, ref_error + i, ref_output + i);
}

// ------------------------------------------------------------
//                G T e s t    A c c u r a c y
// ------------------------------------------------------------
TEST(LMS_AW, Accuracy_AllTaps)
{
    INIT_INPUT_INT32(input,       ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);
    INIT_INPUT_INT32(orig_coeffs, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);
    INIT_INPUT_INT32(ydes,        ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);

    uint32_t pass = 0, fail = 0;

    // Sweep taps exactly like original: 64 → ARR_LEN
    for (uint32_t taps = 64; taps <= ARR_LEN; ++taps)
    {
        bool failed = false;

        memset(states,     0, sizeof(int32_t) * taps);
        memset(output,     0, sizeof(int32_t) * ARR_LEN);
        memset(error,      0, sizeof(int32_t) * ARR_LEN);
        memset(ref_states, 0, sizeof(int32_t) * taps);

        memcpy(coeffs,     orig_coeffs, sizeof(int32_t) * taps);
        memcpy(ref_coeffs, orig_coeffs, sizeof(int32_t) * taps);

        // Generate reference output
        generate_ref_output(taps);

        // DUT (HVX LMS)
        qhdsp_hvx_lms_aw(input, ydes, rate, taps,
                         states, coeffs, error, output, ARR_LEN);

        // Check per-output error, output, states, coeffs
        for (uint32_t j = 0; j < ARR_LEN; ++j)
        {
            if (ref_error[j] != error[j])
            {
                failed = true;
                ADD_FAILURE()
                    << "Error mismatch @j=" << j << " taps=" << taps
                    << " got=" << error[j]
                    << " ref=" << ref_error[j];
                break;
            }
            if (ref_output[j] != output[j])
            {
                failed = true;
                ADD_FAILURE()
                    << "Output mismatch @j=" << j << " taps=" << taps
                    << " got=" << output[j]
                    << " ref=" << ref_output[j];
                break;
            }
        }

        if (!failed)
        {
            // Check states/coeffs (state[0] special case same as original)
            for (uint32_t j = 0; j < taps; ++j)
            {
                if ((ref_states[j] != states[j]) && j != 0)
                {
                    failed = true;
                    ADD_FAILURE()
                        << "State mismatch @j=" << j << " taps=" << taps
                        << " got=" << states[j]
                        << " ref=" << ref_states[j];
                    break;
                }
                if (ref_coeffs[j] != coeffs[j])
                {
                    failed = true;
                    ADD_FAILURE()
                        << "Coeff mismatch @j=" << j << " taps=" << taps
                        << " got=" << coeffs[j]
                        << " ref=" << ref_coeffs[j];
                    break;
                }
            }
        }

        pass += failed ? 0u : 1u;
        fail += failed ? 1u : 0u;
    }

    EXPECT_EQ(fail, 0u)
        << "LMS_AW mismatches detected. Pass=" << pass << " Fail=" << fail;
}

#else
#include <gtest/gtest.h>
TEST(LMS_AW, Unsupported) {
    GTEST_SKIP() << "HVX not supported on this arch.";
}
#endif

int main(int argc,char**argv)
{
    ::testing::InitGoogleTest(&argc,argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
