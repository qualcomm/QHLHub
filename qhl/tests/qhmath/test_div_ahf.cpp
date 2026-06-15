#if RUN_ON_HVX == 1


/**
 * GoogleTest Migration Notes for test_div_ahf.c:
 * ------------------------------------------------
 * Original logic tested qhmath_hvx_div_ahf with:
 * - Positive cases (valid arrays)
 * - Typical flow (random ranges/equivalence)
 * - Boundary checks (vector lengths from 1 to ARR_LEN)
 *
 * Replacements:
 * - INIT_INPUT_FLOAT16 -> FillInputArray() helper
 * - generate_ref_output -> GenerateReference()
 * - Loop over sizes     -> single TEST_F iterating 1..ARR_LEN
 * - Error tolerance     -> EXPECT_LE on absolute error (float)
 */

#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cstdint>
#include <cstring>
#include <random>
#include <cmath>
#include <algorithm>

// Function under test
#include "qhmath_hvx.h"

// Self‑contained size (avoids external headers like inc/qhl_common.h)
#ifndef ARR_LEN
#define ARR_LEN 256
#endif

namespace {

// Local range type to avoid global typedef conflicts
struct RangeFloat16 {
    float lo;
    float hi;
};

// Ranges mirrored from the original C test
static const RangeFloat16 ranges0[] = {
    { -100.0f, -1.0f },
    {  -1.0f,  -0.0f },
    {   0.0f,   1.0f },
    {   1.0f, 100.0f },
    { -50.0f,  -0.0f },
    {   0.0f,  50.0f },
    {   0.0f,   5.0f },
    {   5.0f,  20.0f }
};
static const RangeFloat16 ranges1[] = {
    { -100.0f, -1.0f },
    {  -1.0f,  -0.0f },
    {   0.0f,   1.0f },
    {   1.0f, 100.0f },
    {  50.0f,   0.0f },
    {  -0.0f, -50.0f },
    {   5.0f,  20.0f },
    {   0.0f,   5.0f }
};
static constexpr uint32_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);
static constexpr uint32_t RANGE_CNT1 = sizeof(ranges1) / sizeof(ranges1[0]);

// Deterministic RNG for reproducibility across runs
static std::mt19937 rng_engine{12345};

// Fill a __fp16 array with random values drawn from ranges
static void FillInputArray(__fp16* arr, uint32_t len,
                           const RangeFloat16* ranges, uint32_t range_cnt) {
    std::uniform_int_distribution<uint32_t> pick(0, range_cnt - 1);
    for (uint32_t i = 0; i < len; ++i) {
        const RangeFloat16& r = ranges[pick(rng_engine)];
        std::uniform_real_distribution<float> val_dist(r.lo, r.hi);
        arr[i] = static_cast<__fp16>(val_dist(rng_engine));
    }
}

// Compute reference: float division, cast back to __fp16.
// (Avoid __fp16 params by value.)
static void GenerateReference(const __fp16* numer,
                              const __fp16* denom,
                              __fp16* ref_out,
                              uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        float n = static_cast<float>(numer[i]);
        float d = static_cast<float>(denom[i]);
        // Guard against exact zero denominators (rare, but possible)
        ref_out[i] = (d == 0.0f)
                     ? static_cast<__fp16>(0.0f)
                     : static_cast<__fp16>(n / d);
    }
}

// Fixture
class DivAhfTest : public ::testing::Test {
protected:
    __fp16 n_arr[ARR_LEN];
    __fp16 d_arr[ARR_LEN];
    __fp16 output[ARR_LEN];
    __fp16 ref_output[ARR_LEN];
    const float kTolerance = 2.0f; // matches original test tolerance

    void SetUp() override {
        FillInputArray(n_arr, ARR_LEN, ranges0, RANGE_CNT0);
        FillInputArray(d_arr, ARR_LEN, ranges1, RANGE_CNT1);
        GenerateReference(n_arr, d_arr, ref_output, ARR_LEN);
    }
};

TEST_F(DivAhfTest, AccuracyAcrossLengths) {
    for (uint32_t size = 1; size <= ARR_LEN; ++size) {
        std::memset(output, 0, sizeof(output));
        qhmath_hvx_div_ahf(n_arr, d_arr, output, size);

        for (uint32_t i = 0; i < size; ++i) {
            // Compare in float to avoid half-precision compare quirks
            const float got = static_cast<float>(output[i]);
            const float exp = static_cast<float>(ref_output[i]);
            const float diff = std::fabs(got - exp);
            EXPECT_LE(diff, kTolerance);
        }
    }
}

} // namespace

// Keep main() outside any namespace
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#else
// Non-HVX builds/hosts: compile a trivial main that skips tests.
int main() { return 0; }
#endif

#else

int main() { return 0; }

#endif // RUN_ON_HVX == 1
