#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_ah_convert_aqf32.c:
 * ------------------------------------------------------
 * Original logic tested qhmath_hvx_ah_convert_aqf32 (and its reference)
 * with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays of size 65536+128)
 *   - Typical flow (random data generation)
 *   - Boundary checks (size = 0, size = 1)
 *
 * Original macros/logic and replacements:
 *   - memalign()          -> posix_memalign() wrapped in AllocateAligned()
 *   - Random data loop   -> FillRandomData() helper
 *   - Direct printf checks -> GTest EXPECT/ASSERT statements
 *   - Single main()       -> GTest TEST/TEST_F cases
 */

#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <random>
#include <stdlib.h>  // posix_memalign

extern "C" {
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
}

// Constants matching the legacy C harness
constexpr std::size_t SIZE = 65536 + 128;  // total number of elements  
using IN_TYPE  = int16_t;
using OUT_TYPE = int16_t;
// NOTE: qf32_t comes from headers (Qualcomm packed qfloat32, typedef uint32_t). Do NOT redefine.  
// 128-byte aligned allocation helper (portable on Hexagon)
static void* AllocateAligned(std::size_t alignment, std::size_t size) {
    void* ptr = nullptr;
    if (posix_memalign(&ptr, alignment, size) != 0) {
        return nullptr;
    }
    return ptr;
}

// Fill the input buffer with pseudo-random data similar to the original C test
static void FillRandomData(IN_TYPE* buffer, std::size_t count) {
    std::mt19937 rng(0xDEADBEEF); // deterministic seed
    std::uniform_int_distribution<uint16_t> dist(0, 0xFFFF);
    for (std::size_t i = 0; i < count; ++i) {
        buffer[i] = static_cast<IN_TYPE>(((static_cast<int>(i) << 8) ^ (dist(rng) & 0xFFFF)));
    }
}

class AhConvertAqf32Test : public ::testing::Test {
protected:
    IN_TYPE*   arg_     = nullptr;
    qf32_t*    qf_ref_  = nullptr;
    OUT_TYPE*  int_ref_ = nullptr;
    OUT_TYPE*  int_test_= nullptr;

    void SetUp() override {
        arg_     = static_cast<IN_TYPE*>( AllocateAligned(128, sizeof(IN_TYPE)  * SIZE) );
        qf_ref_  = static_cast<qf32_t*>( AllocateAligned(128, sizeof(qf32_t)    * SIZE) );
        int_ref_ = static_cast<OUT_TYPE*>(AllocateAligned(128, sizeof(OUT_TYPE) * SIZE) );
        int_test_= static_cast<OUT_TYPE*>(AllocateAligned(128, sizeof(OUT_TYPE) * SIZE) );
        ASSERT_NE(arg_,     nullptr);
        ASSERT_NE(qf_ref_,  nullptr);
        ASSERT_NE(int_ref_, nullptr);
        ASSERT_NE(int_test_,nullptr);

        FillRandomData(arg_, SIZE);
        std::memset(qf_ref_,  0, sizeof(qf32_t)    * SIZE);
        std::memset(int_ref_, 0, sizeof(OUT_TYPE)  * SIZE);
        std::memset(int_test_,0, sizeof(OUT_TYPE)  * SIZE);
    }

    void TearDown() override {
        std::free(arg_);
        std::free(qf_ref_);
        std::free(int_ref_);
        std::free(int_test_);
    }

    // Run the full conversion pipeline for a given element count
    void RunConversion(std::size_t count) {
        // Reference: int16 -> qf32
        qhmath_hvx_aqf32_convert_ah_ref(arg_, qf_ref_, static_cast<uint32_t>(count));
        // Reference: qf32 -> int16
        qhmath_hvx_ah_convert_aqf32_ref(qf_ref_, int_ref_, static_cast<uint32_t>(count));
        // Intrinsic: qf32 -> int16 (under test)
        qhmath_hvx_ah_convert_aqf32(qf_ref_, int_test_, static_cast<uint32_t>(count));
    }
};

// Positive / typical flow (full size)
TEST_F(AhConvertAqf32Test, FullSizeMatchesReference) {
    RunConversion(SIZE);
    // qhmath_hvx_cmp_h returns 0 when buffers match (legacy harness semantics)
    int cmp_result = qhmath_hvx_cmp_h(int_ref_, int_test_, static_cast<uint32_t>(SIZE), 1);
    EXPECT_EQ(0, cmp_result) << "Full-size conversion mismatch between reference and intrinsic implementation.";
}

// Zero-size: no-op; verify buffers remain unchanged and comparison over 0 elements is a match
TEST_F(AhConvertAqf32Test, ZeroSizeNoOp) {
    // Seed a small region with sentinels to ensure no writes occur
    for (int i = 0; i < 4; ++i) {
        int_ref_[i]  = static_cast<OUT_TYPE>(-12345);
        int_test_[i] = static_cast<OUT_TYPE>(-12345);
    }
    RunConversion(0);
    for (int i = 0; i < 4; ++i) {
        EXPECT_EQ(int_ref_[i],  static_cast<OUT_TYPE>(-12345));
        EXPECT_EQ(int_test_[i], static_cast<OUT_TYPE>(-12345));
    }
    int cmp_result = qhmath_hvx_cmp_h(int_ref_, int_test_, 0, 1);
    EXPECT_EQ(0, cmp_result) << "Zero-size comparison reported mismatch.";
}

// Single element
TEST_F(AhConvertAqf32Test, SingleElementMatchesReference) {
    RunConversion(1);
    int cmp_result = qhmath_hvx_cmp_h(int_ref_, int_test_, 1, 1);
    EXPECT_EQ(0, cmp_result) << "Single-element conversion mismatch.";
}

// Randomized subset sizes to increase coverage without long runtimes
TEST_F(AhConvertAqf32Test, RandomSubsetSizes) {
    std::mt19937 rng(0x12345678);
    std::uniform_int_distribution<std::size_t> size_dist(1, SIZE);
    for (int iter = 0; iter < 5; ++iter) {
        std::size_t sz = size_dist(rng);
        RunConversion(sz);
        int cmp_result = qhmath_hvx_cmp_h(int_ref_, int_test_, static_cast<uint32_t>(sz), 1);
        EXPECT_EQ(0, cmp_result) << "Mismatch for random size " << sz;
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
