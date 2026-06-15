#if RUN_ON_HVX == 1


#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <algorithm>

#include "qhmath_hvx.h"
#include "qhdsp_test_common.h" // calculate_SNR_hf

namespace {

#ifndef ARR_LEN
#define ARR_LEN 256
#endif

static void GenerateRandomInput(__fp16* arr, std::size_t len,
                                float low = 0.0f, float high = 20.0f) {
    std::mt19937 rng(0xC0FFEE); // deterministic seed
    std::uniform_real_distribution<float> dist(low, high);
    for (std::size_t i = 0; i < len; ++i) {
        arr[i] = static_cast<__fp16>(dist(rng));
    }
}

static void GenerateReference(const __fp16* input, __fp16* ref, std::size_t len) {
    for (std::size_t i = 0; i < len; ++i) {
        ref[i] = static_cast<__fp16>(std::expf(static_cast<float>(input[i])));
    }
}

class ExpAhfTest : public ::testing::Test {
protected:
    __fp16 input[ARR_LEN];
    __fp16 reference[ARR_LEN];
    __fp16 output[ARR_LEN];

    static constexpr float TOLERANCE_PERCENT = 3.0f;

    void SetUp() override {
        GenerateRandomInput(input, ARR_LEN, 0.0f, 20.0f);
        GenerateReference(input, reference, ARR_LEN);
    }

    // Compare using float (avoid __fp16 by-value in parameters).
    // Robust to non-finite results (inf/NaN) to avoid NaN error math.
    static void ExpectCloseF(float actual_f, float expected_f) {
        const bool exp_inf = std::isinf(expected_f);
        const bool act_inf = std::isinf(actual_f);
        const bool exp_nan = std::isnan(expected_f);
        const bool act_nan = std::isnan(actual_f);

        // --- Special cases first ---
        if (exp_inf || act_inf) {
            // If both saturated to +inf, treat as match.
            if (exp_inf && act_inf) {
                SUCCEED();
                return;
            }
            // Only one is inf -> mismatch.
            ADD_FAILURE() << "Non-finite mismatch (one is inf): "
                          << "expected=" << expected_f << " actual=" << actual_f;
            return;
        }
        if (exp_nan || act_nan) {
            // If both are NaN, treat as match; else mismatch.
            if (exp_nan && act_nan) {
                SUCCEED();
                return;
            }
            ADD_FAILURE() << "Non-finite mismatch (one is NaN): "
                          << "expected=" << expected_f << " actual=" << actual_f;
            return;
        }

        // --- Regular finite comparison via percent tolerance ---
        float abs_error   = std::fabs(actual_f - expected_f);
        float allowed_err = (TOLERANCE_PERCENT / 100.0f) * std::fabs(expected_f);
        if (expected_f == 0.0f) {
            // Absolute epsilon when expected is exactly zero
            allowed_err = TOLERANCE_PERCENT / 100.0f;
        }
        EXPECT_LE(abs_error, allowed_err);
    }
};

} // namespace

// Invalid inputs (ADSP-safe: skip nonzero-length nullptr cases)
TEST_F(ExpAhfTest, InvalidInputs) {
    struct InvalidCase {
        __fp16* in;
        __fp16* out;
        uint32_t len;
        int32_t expected_ret;
    } cases[] = {
        {input,  output,  0,       -1},
        {input,  nullptr, ARR_LEN, -1},
        {input,  nullptr, 0,       -1},
        {nullptr, output, ARR_LEN, -1},
        {nullptr, output, 0,       -1},
        {nullptr, nullptr, ARR_LEN, -1},
        {nullptr, nullptr, 0,       -1},
        {input,  output,  ARR_LEN,  0} // valid case
    };

    for (const auto& c : cases) {
#if defined(RUN_ON_ADSP)
        if ((c.in == nullptr || c.out == nullptr) && c.len != 0) {
            continue; // skip risky invalid-pointer cases on ADSP
        }
#endif
        if (c.out) {
            std::memset(c.out, 0, sizeof(__fp16) * ARR_LEN);
        }
        int32_t ret = qhmath_hvx_exp_ahf(c.in, c.out, c.len);
        EXPECT_EQ(ret, c.expected_ret);
    }
}

// Accuracy: lengths 1..ARR_LEN
TEST_F(ExpAhfTest, AccuracyAcrossLengths) {
    for (std::size_t len = 1; len <= ARR_LEN; ++len) {
        std::memset(output, 0, sizeof(__fp16) * ARR_LEN);
        int32_t ret = qhmath_hvx_exp_ahf(input, output, static_cast<uint32_t>(len));
        ASSERT_EQ(ret, 0) << "Function returned error for length " << len;

        for (std::size_t i = 0; i < len; ++i) {
            const float act_f = static_cast<float>(output[i]);
            const float exp_f = static_cast<float>(reference[i]);
            ExpAhfTest::ExpectCloseF(act_f, exp_f);
        }
    }
}

// Optional: SNR check (positive SNR expected)
TEST_F(ExpAhfTest, SignalToNoiseRatio) {
    std::memset(output, 0, sizeof(__fp16) * ARR_LEN);
    int32_t ret = qhmath_hvx_exp_ahf(input, output, static_cast<uint32_t>(ARR_LEN));
    ASSERT_EQ(ret, 0);
    float snr = calculate_SNR_hf(output, reference, static_cast<uint32_t>(ARR_LEN));
    EXPECT_GT(snr, 0.0f) << "SNR should be positive for a correct implementation.";
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#else
int main() { return 0; }
#endif

#else

int main() { return 0; }

#endif // RUN_ON_HVX == 1
