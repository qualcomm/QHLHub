#if RUN_ON_HVX == 1


#if __HEXAGON_ARCH__ >= 68

/**
 * GoogleTest for qhmath_hvx_acos_ahf (DSP-safe)
 * - Avoids passing __fp16 by value (use float or pointers)
 * - Removes EXPECT_NO_THROW (exceptions disabled on Hexagon)
 * - Zero-length test uses valid pointers (no-op) and checks no writes
 */

#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

// Function under test (C linkage)
extern "C" void qhmath_hvx_acos_ahf(const __fp16* input, __fp16* output, uint32_t size);

namespace {

struct RangeFloat { float lo; float hi; };

constexpr size_t ARR_LEN = 1024; // same as original ARR_LEN macro
constexpr float  ERROR_PERCENT_THRESHOLD = 10.5f; // legacy threshold from C test
static const RangeFloat ranges0[] = { { -1.0f, 1.0f } };
constexpr size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(*ranges0);

/* Fill the input vector with deterministic values spanning the range */
static void GenerateInput(std::vector<__fp16>& input) {
    input.resize(ARR_LEN);
    for (size_t i = 0; i < ARR_LEN; ++i) {
        const size_t range_index = i % RANGE_CNT0;
        const float lo = ranges0[range_index].lo;
        const float hi = ranges0[range_index].hi;
        input[i] = static_cast<__fp16>(lo + (hi - lo) * static_cast<float>(i) / static_cast<float>(ARR_LEN));
    }
}

/* Compute reference results using std::acos (operate in float, store as __fp16) */
static void GenerateReference(const std::vector<__fp16>& input, std::vector<__fp16>& ref) {
    ref.resize(ARR_LEN);
    for (size_t i = 0; i < ARR_LEN; ++i) {
        ref[i] = static_cast<__fp16>(std::acos(static_cast<float>(input[i])));
    }
}

/* Compute error percent — operate with float arguments (no __fp16 by value) */
static inline float ComputeErrorPercent(float ref_f, float out_f) {
    if (std::fabs(ref_f) < 1e-12f) {
        // near zero reference → use absolute error scaled as percent of 1
        return std::fabs(out_f - ref_f) * 100.0f;
    }
    return std::fabs((ref_f - out_f) / ref_f) * 100.0f;
}

/* Test fixture */
class AcosAhfTest : public ::testing::Test {
protected:
    std::vector<__fp16> input_;
    std::vector<__fp16> reference_;

    void SetUp() override {
        GenerateInput(input_);
        GenerateReference(input_, reference_);
    }

    // Run kernel and verify results for a given size
    void RunAndValidate(uint32_t size) {
        ASSERT_LE(size, static_cast<uint32_t>(ARR_LEN)) << "Test size exceeds buffer";

        std::vector<__fp16> output(size, static_cast<__fp16>(0));
        qhmath_hvx_acos_ahf(input_.data(), output.data(), size);

        for (uint32_t i = 0; i < size; ++i) {
            const float ref_f = static_cast<float>(reference_[i]);
            const float out_f = static_cast<float>(output[i]);
            const float err_percent = ComputeErrorPercent(ref_f, out_f);
            EXPECT_LE(err_percent, ERROR_PERCENT_THRESHOLD)
                << "Input[" << i << "]=" << static_cast<float>(input_[i])
                << ", Expected=" << ref_f << ", Got=" << out_f
                << ", Error%=" << err_percent;
        }
    }
};

/* Positive / typical cases */
TEST_F(AcosAhfTest, FullLength) {
    RunAndValidate(static_cast<uint32_t>(ARR_LEN));
}

/* Boundary case: single element */
TEST_F(AcosAhfTest, SingleElement) {
    RunAndValidate(1);
}

/* Zero-length — safe no-op with valid pointers, ensure no writes */
TEST_F(AcosAhfTest, ZeroLengthNoOp) {
    // Prepare aligned small buffers to make HVX happy (even if not strictly required)
    alignas(128) __fp16 in_one = static_cast<__fp16>(0.25f);
    alignas(128) __fp16 out_one = static_cast<__fp16>(-1.0f);  // sentinel

    // size == 0 → function should do nothing (no writes to out_one)
    qhmath_hvx_acos_ahf(&in_one, &out_one, 0);

    // out_one must remain the sentinel
    EXPECT_EQ(static_cast<float>(out_one), -1.0f);
}

/* Parameterized test for representative sizes */
class AcosAhfSizeTest : public AcosAhfTest, public ::testing::WithParamInterface<uint32_t> {};
TEST_P(AcosAhfSizeTest, VariousSizes) {
    RunAndValidate(GetParam());
}
INSTANTIATE_TEST_SUITE_P(
    SizeVariants,
    AcosAhfSizeTest,
    ::testing::Values(2u, 8u, 16u, 32u, 64u, 128u, 256u, 512u)
);

} // namespace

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
