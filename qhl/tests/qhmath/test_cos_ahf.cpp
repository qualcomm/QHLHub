#if RUN_ON_HVX == 1


/**
 * GoogleTest Migration Notes for test_cos_ahf.c:
 * --------------------------------------------------
 * Original logic tested qhmath_hvx_cos_ahf with:
 * - Invalid inputs (NULL pointers, zero size)
 * - Positive cases (valid arrays)
 * - Typical flow (vector lengths from 1 to ARR_LEN)
 * - Boundary checks (size = 0, size = ARR_LEN)
 *
 * Replacements:
 * - INIT_INPUT_FLOAT16 -> GenerateRandomInput()
 * - generate_ref_output -> GenerateReference()
 * - memset(output,0,…)  -> std::fill
 * - Loops over sizes    -> loop in TEST_F
 * - Tolerance           -> EXPECT_NEAR, 0.0005f
 */
#if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79
#include <gtest/gtest.h>
#include <cstdint>
#include <cstring>
#include <random>
#include <cmath>
#include "qhmath_hvx.h"
#include "qhmath.h"

// Fallback constants
constexpr std::size_t ARR_LEN   = 256;
constexpr float       TOLERANCE = 0.0005f;

// ---------------------------------------------------------------------------
// Safe no-throw macros for -fno-exceptions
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

namespace {

// Keep helper types local to avoid global conflicts.
struct RangeFloat16 { float lo; float hi; };

static const RangeFloat16 ranges0[] = {
    { -100.0f, -1.0f },
    { -3.14f,   3.14f },
    {  1.0f,  100.0f }
};
static const std::size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

// Deterministic RNG for reproducibility across CI
static std::mt19937 rng_engine{12345};

// NOTE: Return `float` (not __fp16) to satisfy toolchains that disallow
// half-precision return types. Cast to __fp16 at assignment sites.
static float RandomFloatInRange(const RangeFloat16& r) {
    std::uniform_real_distribution<float> dist(r.lo, r.hi);
    return dist(rng_engine);
}

// Fill the input array with random values drawn from the supplied ranges,
// casting each sampled float to __fp16 at assignment.
static void GenerateRandomInput(__fp16* input, std::size_t len) {
    for (std::size_t i = 0; i < len; ++i) {
        const RangeFloat16& range = ranges0[i % RANGE_CNT0];
        input[i] = static_cast<__fp16>(RandomFloatInRange(range));
    }
}

// Compute reference results using the scalar qhmath_cos_f implementation.
static void GenerateReference(const __fp16* input, __fp16* ref_output, std::size_t len) {
    for (std::size_t i = 0; i < len; ++i) {
        float val = static_cast<float>(input[i]);
        ref_output[i] = static_cast<__fp16>(qhmath_cos_f(val));
    }
}

class CosAhfTest : public ::testing::Test {
protected:
    __fp16 input[ARR_LEN];
    __fp16 ref_output[ARR_LEN];
    __fp16 output[ARR_LEN];

    void SetUp() override {
        GenerateRandomInput(input, ARR_LEN);
        GenerateReference(input, ref_output, ARR_LEN);
    }

    void CompareSlice(std::size_t size) {
        for (std::size_t i = 0; i < size; ++i) {
            float expected = static_cast<float>(ref_output[i]);
            float actual   = static_cast<float>(output[i]);
            EXPECT_NEAR(expected, actual, TOLERANCE)
                << "Mismatch at index " << i << " for vector length " << size;
        }
    }
};

// Positive / typical flow: lengths 1..ARR_LEN
TEST_F(CosAhfTest, VaryingLengths) {
    for (std::size_t len = 1; len <= ARR_LEN; ++len) {
        std::fill(std::begin(output), std::end(output), static_cast<__fp16>(0));
        qhmath_hvx_cos_ahf(input, output, static_cast<uint32_t>(len));
        CompareSlice(len);
    }
}


// Boundary: zero length
TEST_F(CosAhfTest, ZeroLength) {
    // Fill with a non-zero sentinel to detect any unintended writes.
    const __fp16 kSentinel = static_cast<__fp16>(1.0f);
    std::fill(std::begin(output), std::end(output), kSentinel);

    // Call with length = 0; function must not write anything.
    EXPECT_NO_THROW_SAFE(qhmath_hvx_cos_ahf(input, output, 0u));

    // Verify buffer remained unchanged. Compare as float to avoid __fp16 quirks.
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(static_cast<float>(output[i]),
                    static_cast<float>(kSentinel),
                    1e-6f) << "Output modified at index " << i;
    }
}


// Boundary: full length
TEST_F(CosAhfTest, FullLength) {
    std::fill(std::begin(output), std::end(output), static_cast<__fp16>(0));
    qhmath_hvx_cos_ahf(input, output, static_cast<uint32_t>(ARR_LEN));
    CompareSlice(ARR_LEN);
}

// Invalid input checks (compile-safe in no-exception builds)
TEST(CosAhfInvalidInput, NullInputPointer) {
    __fp16 dummy_out[ARR_LEN];
    EXPECT_NO_THROW_SAFE(qhmath_hvx_cos_ahf(nullptr, dummy_out, ARR_LEN));
}

TEST(CosAhfInvalidInput, NullOutputPointer) {
    __fp16 dummy_in[ARR_LEN];
    std::fill(std::begin(dummy_in), std::end(dummy_in), static_cast<__fp16>(1.0f));
    EXPECT_NO_THROW_SAFE(qhmath_hvx_cos_ahf(dummy_in, nullptr, ARR_LEN));
}

TEST(CosAhfInvalidInput, NullBothPointers) {
    EXPECT_NO_THROW_SAFE(qhmath_hvx_cos_ahf(nullptr, nullptr, ARR_LEN));
}

} // namespace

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
