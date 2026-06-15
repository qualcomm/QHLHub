#if RUN_ON_HVX == 1
#if __HEXAGON_ARCH__ >= 68
#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include <hexagon_types.h>
#include <hexagon_cache.h>
#include "qhdsp_hvx.h"
#include "qhl_common.h"

#define TOLERANCE 0.5f

static range_float_t ranges0[] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static __fp16 input [ARR_LEN];
static __fp16 ydes  [ARR_LEN];
static __fp16 rate  = 0.0001f;

static __fp16 __attribute__((aligned(128))) states[ARR_LEN];
static __fp16 __attribute__((aligned(128))) coeffs[ARR_LEN];

static __fp16 error [ARR_LEN];
static __fp16 output[ARR_LEN];
static __fp16 orig_coeffs[ARR_LEN];

static float  ref_states[ARR_LEN];
static float  ref_coeffs[ARR_LEN];
static float  ref_error [ARR_LEN];
static float  ref_output[ARR_LEN];

#define RANGE_CNT0 (sizeof(ranges0)/sizeof(*ranges0))

static inline int32_t check_diff(float x, const __fp16* y, float tol)
{
    float d = x - (float)(*y); if (d < 0) d = -d; return d > tol;
}

static void lms(float in, float yd, float rt, uint32_t taps,
                float *st, float *cf, float *er, float *out)
{
    float sum = 0.0f;
    st[0] = in;
    for (uint32_t i = 0; i < taps; ++i) sum += cf[i] * st[i];
    *out = sum;
    float err = yd - sum;
    *er = err;
    err = err * rt;
    for (uint32_t i = 0; i < taps; ++i) cf[i] = cf[i] + err * st[i];
    for (int32_t i = (int32_t)taps - 1; i > 0; --i) st[i] = st[i-1];
}

inline static void generate_ref_output(uint32_t taps)
{
    for (uint32_t i = 0; i < ARR_LEN; ++i)
        lms((float)input[i], (float)ydes[i], (float)rate, taps,
            ref_states, ref_coeffs, ref_error + i, ref_output + i);
}

TEST(LMS_AHF, Accuracy_AllTaps)
{
    INIT_INPUT_FLOAT16(input,       ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);
    INIT_INPUT_FLOAT16(orig_coeffs, ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);
    INIT_INPUT_FLOAT16(ydes,        ARR_LEN, ranges0, RANGE_CNT0, RAND_MAX);

    uint32_t pass = 0, fail = 0;

    for (uint32_t taps = 64; taps <= ARR_LEN; ++taps) {
        bool failed = false;

        memset(states,     0, sizeof(__fp16) * taps);
        memset(output,     0, sizeof(__fp16) * ARR_LEN);
        memset(error,      0, sizeof(__fp16) * ARR_LEN);
        memset(ref_states, 0, sizeof(float)  * taps);

        memcpy(coeffs, orig_coeffs, sizeof(__fp16) * taps);
        for (uint32_t j = 0; j < taps; ++j) ref_coeffs[j] = (float)orig_coeffs[j];

        generate_ref_output(taps);

        // Note: rate is passed by pointer in AHF API
        qhdsp_hvx_lms_ahf(input, ydes, &rate, taps,
                          states, coeffs, error, output, ARR_LEN);

        for (uint32_t j = 0; j < ARR_LEN && !failed; ++j) {
            if (check_diff(ref_error[j],  error  + j, TOLERANCE)) {
                failed = true;
                ADD_FAILURE() << "Error mismatch @j=" << j << " taps=" << taps
                              << " got=" << (float)error[j] << " ref=" << ref_error[j];
            }
            if (check_diff(ref_output[j], output + j, TOLERANCE)) {
                failed = true;
                ADD_FAILURE() << "Output mismatch @j=" << j << " taps=" << taps
                              << " got=" << (float)output[j] << " ref=" << ref_output[j];
            }
        }
        for (uint32_t j = 0; j < taps && !failed; ++j) {
            if (check_diff(ref_states[j], states + j, 0.0f) && j != 0) {
                failed = true;
                ADD_FAILURE() << "State mismatch @j=" << j << " taps=" << taps
                              << " got=" << (float)states[j] << " ref=" << ref_states[j];
            }
            if (check_diff(ref_coeffs[j], coeffs + j, TOLERANCE)) {
                failed = true;
                ADD_FAILURE() << "Coeff mismatch @j=" << j << " taps=" << taps
                              << " got=" << (float)coeffs[j] << " ref=" << ref_coeffs[j];
            }
        }

        fail += failed ? 1u : 0u;
        pass += failed ? 0u : 1u;
    }

    EXPECT_EQ(fail, 0u) << "Some taps failed. Passed=" << pass << " Failed=" << fail;
}
#else
#include <gtest/gtest.h>
TEST(LMS_AHF, Unsupported){ GTEST_SKIP() << "HVX float16 not supported on this arch."; }
#endif

int main(int argc,char**argv)
{
	::testing::InitGoogleTest(&argc,argv);
	return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
