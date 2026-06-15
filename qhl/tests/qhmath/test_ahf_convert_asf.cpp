#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_ahf_convert_asf.c:
 * ----------------------------------------------------
 * Original logic tested qhmath_hvx_ahf_convert_asf with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid random float array)
 *   - Typical flow (random range covering full float16 limits)
 *   - Boundary checks (full range of representable values)
 *
 * Original macros/logic and replacements:
 *   - memalign() -> Replaced by posix_memalign() in SetUp()
 *   - Random data generation -> Kept, but moved into helper FillRandom()
 *   - Reference conversion (__fp16 cast) -> Helper GenerateReference()
 *   - Looped comparisons -> Replaced by EXPECT_EQ inside a loop
 *   - Stand‑alone main() -> Removed; tests are now individual TEST cases
 */
#if __HEXAGON_ARCH__ >= 68
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <random>

// Include the headers that declare the function under test.
// Adjust the include paths as needed for your project layout.
extern "C" {
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
}

// Constants matching the original test
constexpr std::size_t SIZE = 2560 * 64;
using IN_TYPE  = float;
using OUT_TYPE = __fp16;

// Helper to allocate aligned memory (128‑byte alignment as in the original)
template <typename T>
static T* AlignedAlloc(std::size_t count) {
    void* ptr = nullptr;
    // posix_memalign requires the alignment to be a power of two and a multiple of sizeof(void*)
    if (posix_memalign(&ptr, 128, count * sizeof(T)) != 0) {
        return nullptr;
    }
    return static_cast<T*>(ptr);
}

// Helper to fill the input buffer with random values spanning the full fp16 range
static void FillRandom(IN_TYPE* buf, std::size_t count) {
    std::mt19937 rng{std::random_device{}()};
    std::uniform_real_distribution<float> dist(-65504.0f, 65504.0f);
    for (std::size_t i = 0; i < count; ++i) {
        buf[i] = dist(rng);
    }
}

// Helper to generate reference conversion using the compiler's built‑in cast
static void GenerateReference(const IN_TYPE* src, OUT_TYPE* dst, std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) {
        dst[i] = static_cast<OUT_TYPE>(src[i]);
    }
}

// Test fixture that handles allocation / deallocation
class AhfConvertAsfTest : public ::testing::Test {
protected:
    IN_TYPE*  arg_      = nullptr;
    OUT_TYPE* ref_      = nullptr;
    OUT_TYPE* test_     = nullptr;

    void SetUp() override {
        arg_  = AlignedAlloc<IN_TYPE>(SIZE);
        ref_  = AlignedAlloc<OUT_TYPE>(SIZE);
        test_ = AlignedAlloc<OUT_TYPE>(SIZE);
        ASSERT_NE(arg_, nullptr);
        ASSERT_NE(ref_, nullptr);
        ASSERT_NE(test_, nullptr);
    }

    void TearDown() override {
        std::free(arg_);
        std::free(ref_);
        std::free(test_);
    }
};

// ---------------------------------------------------------------------------
// Invalid input tests
// ---------------------------------------------------------------------------

TEST(AhfConvertAsfInvalidInput, NullInputPointer) {
    // Passing a null source pointer should not crash; behavior is undefined,
    // but the function must handle it gracefully (e.g., early return).
    // The original test did not cover this, so we simply ensure no crash.
    OUT_TYPE* out = AlignedAlloc<OUT_TYPE>(SIZE);
    ASSERT_NE(out, nullptr);
    // Expect that the function does not dereference the null pointer.
    // Since the implementation may assert, we guard with a try/catch if it throws.
    // Here we just call it; if it crashes the test framework will report a failure.
    qhmath_hvx_ahf_convert_asf(nullptr, out, SIZE);
    std::free(out);
}

TEST(AhfConvertAsfInvalidInput, NullOutputPointer) {
    IN_TYPE* in = AlignedAlloc<IN_TYPE>(SIZE);
    ASSERT_NE(in, nullptr);
    // Fill with deterministic data to avoid uninitialized reads.
    std::fill_n(in, SIZE, 0.0f);
    // Call with null destination.
    qhmath_hvx_ahf_convert_asf(in, nullptr, SIZE);
    std::free(in);
}

TEST(AhfConvertAsfInvalidInput, ZeroSize) {
    IN_TYPE* in = AlignedAlloc<IN_TYPE>(SIZE);
    OUT_TYPE* out = AlignedAlloc<OUT_TYPE>(SIZE);
    ASSERT_NE(in, nullptr);
    ASSERT_NE(out, nullptr);
    // Even with valid pointers, a size of 0 should result in a no‑op.
    qhmath_hvx_ahf_convert_asf(in, out, 0);
    std::free(in);
    std::free(out);
}

// ---------------------------------------------------------------------------
// Positive / typical flow test
// ---------------------------------------------------------------------------

TEST_F(AhfConvertAsfTest, MatchesReferenceConversion) {
    // Prepare random input covering the full representable range of fp16.
    FillRandom(arg_, SIZE);

    // Generate reference results using the built‑in cast.
    GenerateReference(arg_, ref_, SIZE);

    // Run the HVX implementation.
    qhmath_hvx_ahf_convert_asf(arg_, test_, SIZE);

    // Verify bit‑exact equality for every element.
    for (std::size_t i = 0; i < SIZE; ++i) {
        EXPECT_EQ(ref_[i], test_[i]) << "Mismatch at index " << i;
    }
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
