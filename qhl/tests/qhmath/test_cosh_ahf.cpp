#if RUN_ON_HVX == 1


/**
 * GoogleTest Migration Notes for test_cosh_ahf.c:
 * ------------------------------------------------
 * Original logic tested qhmath_hvx_cosh_ahf with:
 * - Invalid inputs (NULL pointers, zero size)
 * - Positive cases (valid arrays)
 * - Typical flow (linear range generation)
 * - Boundary checks (percent-error tolerance)
 *
 * Replacements:
 * - INIT_INPUT_FLOAT -> generate_input_float()
 * - Reference -> generate_ref_output()
 * - size loop -> full-size check
 * - Error percentage -> EXPECT_LE with tolerance
 */
#if __HEXAGON_ARCH__ >= 68
#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>

// Function under test must be linked from your HVX library.
extern "C" void qhmath_hvx_cosh_ahf(const __fp16* input,
                                    __fp16* output,
                                    uint32_t size);

// ---------------------------------------------------------------------------
// No-exception safe macros (avoid try/catch when compiled with -fno-exceptions)
// ---------------------------------------------------------------------------
#ifndef EXPECT_NO_THROW_SAFE
#  if defined(GTEST_HAS_EXCEPTIONS) && GTEST_HAS_EXCEPTIONS
#    define EXPECT_NO_THROW_SAFE(stmt) EXPECT_NO_THROW(stmt)
#  else
#    define EXPECT_NO_THROW_SAFE(stmt) do { (void)(stmt); } while (0)
#  endif
#endif

#ifndef ASSERT_NO_THROW_SAFE
#  if defined(GTEST_HAS_EXCEPTIONS) && GTEST_HAS_EXCEPTIONS
#    define ASSERT_NO_THROW_SAFE(stmt) ASSERT_NO_THROW(stmt)
#  else
#    define ASSERT_NO_THROW_SAFE(stmt) do { (void)(stmt); } while (0)
#  endif
#endif

// Self-contained size
constexpr std::size_t ARR_LEN = 256;

// Local helpers (avoid global typedef name conflicts)
struct range_float_t {
    float lo;
    float hi;
};
static const range_float_t ranges0[] = {
    { -40.0f, 40.0f }
};

static __fp16 input[ARR_LEN];
static __fp16 ref_output[ARR_LEN];
static __fp16 output[ARR_LEN];

inline static void generate_ref_output(std::size_t size)
{
    for (std::size_t i = 0; i < size; ++i) {
        ref_output[i] =
            static_cast<__fp16>(std::cosh(static_cast<float>(input[i])));
    }
}
inline static void generate_input_float(__fp16* dst,
                                        std::size_t length,
                                        const range_float_t* range)
{
    // Linear interpolation between lo and hi
    float lo = range[0].lo;
    float hi = range[0].hi;
    for (std::size_t i = 0; i < length; ++i) {
        float t = (length > 0) ? static_cast<float>(i) / static_cast<float>(length) : 0.0f;
        dst[i] = static_cast<__fp16>(lo + (hi - lo) * t);
    }
}

// Percent error on floats (avoid __fp16 by-value params)
static float PercentErrorF(float expected, float actual) {
    if (expected == 0.0f) {
        return std::fabs(actual) * 100.0f;
    }
    return std::fabs((expected - actual) / expected) * 100.0f;
}

class CoshAHFTest : public ::testing::Test {
protected:
    void SetUp() override {
        generate_input_float(input, ARR_LEN, ranges0);
        generate_ref_output(ARR_LEN);
    }
};

// Positive / typical flow test
TEST_F(CoshAHFTest, ValidInputProducesCorrectResults) {
    std::memset(output, 0, sizeof(output));
    qhmath_hvx_cosh_ahf(input, output, static_cast<uint32_t>(ARR_LEN));
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
        float e = static_cast<float>(ref_output[i]);   // expected
        float a = static_cast<float>(output[i]);       // actual

        // --- Special cases first to avoid NaN in percent-error calculations ---
        if (std::isinf(e) || std::isinf(a)) {
            // cosh is non-negative; treat matching infinities as pass.
            if (std::isinf(e) && std::isinf(a)) {
                continue; // match
            } else {
                ADD_FAILURE() << "Mismatch at index " << i
                              << " (input=" << static_cast<float>(input[i])
                              << ", expected=" << e
                              << ", got=" << a << ") [one is inf]";
                continue;
            }
        }
        if (std::isnan(e) || std::isnan(a)) {
            // Treat NaN/NaN as pass; else mismatch.
            if (std::isnan(e) && std::isnan(a)) {
                continue; // match
            } else {
                ADD_FAILURE() << "Mismatch at index " << i
                              << " (input=" << static_cast<float>(input[i])
                              << ", expected=" << e
                              << ", got=" << a << ") [one is NaN]";
                continue;
            }
        }

        // --- Regular finite comparison via percent error ---
        float err_percent = PercentErrorF(e, a);
        EXPECT_LE(err_percent, 6.5f)
            << "Mismatch at index " << i
            << " (input=" << static_cast<float>(input[i])
            << ", expected=" << e
            << ", got=" << a
            << ", err%=" << err_percent << ")";
    }
}

// Invalid input tests (use size=0 to avoid deref when pointers are null)
TEST(CoshAHFInvalidTest, NullInputPointer) {
    EXPECT_NO_THROW_SAFE(qhmath_hvx_cosh_ahf(nullptr, output, 0));
}
TEST(CoshAHFInvalidTest, NullOutputPointer) {
    EXPECT_NO_THROW_SAFE(qhmath_hvx_cosh_ahf(input, nullptr, 0));
}
TEST(CoshAHFInvalidTest, ZeroSize) {
    // Fill with a safe sentinel and ensure it's preserved.
    const __fp16 kSentinel = static_cast<__fp16>(1.0f);
    std::fill(std::begin(output), std::end(output), kSentinel);
    EXPECT_NO_THROW_SAFE(qhmath_hvx_cosh_ahf(input, output, 0));
    for (auto v : output) {
        EXPECT_NEAR(static_cast<float>(v), static_cast<float>(kSentinel), 1e-6f);
    }
}

// Boundary test: single element -- minimal path (avoid isinf/isnan & percent-error)
TEST(CoshAHFInvalidTest, SingleElement) {
    __fp16 single_in[1]  = { static_cast<__fp16>(0.0f) };
    __fp16 single_out[1] = { static_cast<__fp16>(0.0f) };
    qhmath_hvx_cosh_ahf(single_in, single_out, 1);

    const float expected_f = std::cosh(0.0f);                   // 1.0f
    const float actual_f   = static_cast<float>(single_out[0]); // convert from __fp16
    EXPECT_NEAR(actual_f, expected_f, 1e-6f);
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
