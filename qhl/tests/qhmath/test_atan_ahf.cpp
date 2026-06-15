#if RUN_ON_HVX == 1


/**
 * GoogleTest Migration Notes for test_atan_ahf.c:
 * (Retained: random input in [-1000, 1000], reference with atanf,
 *  per-element error% <= 5 check, plus zero-size and null-pointer edge cases.)
 */
#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68)

#include <gtest/gtest.h>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <random>
#include <vector>
#include <algorithm>  // for std::fill

#include "qhmath_hvx.h"
#include "qhblas_test.h"   // provides ARR_LEN and range_float16_t with {lo, hi}

// Use the existing range_float16_t (lo/hi) from your headers
static const range_float16_t ranges0[] = {
    { -1000.0f, 1000.0f }
};

class AtanAHFTest : public ::testing::Test {
protected:
    static constexpr uint32_t kSize = ARR_LEN;  // ARR_LEN comes from qhblas_test.h

    std::vector<__fp16> input_;
    std::vector<__fp16> ref_output_;
    std::vector<__fp16> output_;

    // Fill `input_` with random values inside the defined ranges
    void FillRandomInput() {
        std::mt19937 rng(12345); // deterministic seed for reproducibility
        std::uniform_real_distribution<float> dist(ranges0[0].lo, ranges0[0].hi);
        for (uint32_t i = 0; i < kSize; ++i) {
            float val = dist(rng);
            input_[i] = static_cast<__fp16>(val);
        }
    }

    // Compute reference results using the scalar `atanf`
    void GenerateReference() {
        for (uint32_t i = 0; i < kSize; ++i) {
            ref_output_[i] = static_cast<__fp16>(atanf(static_cast<float>(input_[i])));
        }
    }

    // Percent error helper: pass floats (Hexagon toolchain disallows __fp16 by value)
    static float PercentError(float ref, float val) {
        if (ref == 0.0f) {
            // When reference is zero, use absolute error scaled to "percent units"
            return std::fabs(val) * 100.0f;
        }
        return std::fabs((ref - val) / ref) * 100.0f;
    }

    void SetUp() override {
        input_.resize(kSize);
        ref_output_.resize(kSize);
        output_.resize(kSize);
        FillRandomInput();
        GenerateReference();
        std::fill(output_.begin(), output_.end(), static_cast<__fp16>(0));
    }
};

// Accuracy test – mirrors the original positive-case loop
TEST_F(AtanAHFTest, AccuracyWithinTolerance) {
    qhmath_hvx_atan_ahf(input_.data(), output_.data(), static_cast<uint32_t>(kSize));

    for (uint32_t i = 0; i < kSize; ++i) {
        float ref = static_cast<float>(ref_output_[i]);
        float got = static_cast<float>(output_[i]);
        float err_percent = PercentError(ref, got);

        EXPECT_LE(err_percent, 5.0f)
            << "Input[" << i << "] = " << static_cast<float>(input_[i])
            << ", Expected = " << ref
            << ", Got = " << got
            << ", Error% = " << err_percent;
    }
}

// Edge case: zero length vector – should be a no‑op and not crash
TEST(AtanAHFInvalidTest, ZeroSize) {
    __fp16 dummy_in  = static_cast<__fp16>(0);
    __fp16 dummy_out = static_cast<__fp16>(0);
    qhmath_hvx_atan_ahf(&dummy_in, &dummy_out, 0u);
    SUCCEED();
}

// Edge case: null pointers (behavior library-defined; here we just call)
TEST(AtanAHFInvalidTest, NullPointers) {
    qhmath_hvx_atan_ahf(nullptr, nullptr, 10);
    SUCCEED();
}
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
