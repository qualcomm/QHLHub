#if RUN_ON_HVX == 1

#if __HEXAGON_ARCH__ >= 68

/**
 * GoogleTest for qhmath_hvx_ab_convert_aqf32 (DSP-safe)
 * - Uses header-defined qf32_t (Qualcomm qfloat32, typedef uint32_t) — do not redefine.
 * - Avoids exceptions-only macros (EXPECT_NO_THROW) — Hexagon builds typically use -fno-exceptions.
 * - Disables null-pointer test (unsafe on cDSP and not present in the original C harness).
 * - Keeps zero-size test with valid aligned pointers for a safe no-op path.
 * - Mirrors the original C test size/pattern and bit-wise comparison.
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"

constexpr int SIZE = 65536 + 100;  // original C test size

using IN_TYPE  = int8_t;
using OUT_TYPE = int8_t;
// qf32_t is provided by the headers (typedef uint32_t). Do NOT redefine it.

/* Helper to allocate 128-byte aligned memory and zero-initialize it */
template <typename T>
static T* AllocateAligned(std::size_t count) {
    void* p = nullptr;
    if (posix_memalign(&p, 128, sizeof(T) * count) != 0) {
        return nullptr;
    }
    std::memset(p, 0, sizeof(T) * count);
    return static_cast<T*>(p);
}

/* Deterministic pseudo-random 16-bit generator (LCG) to fill input like the C test */
static inline uint16_t Rand16LCG(uint32_t& state) {
    state = 1103515245u * state + 12345u;
    return static_cast<uint16_t>((state >> 16) & 0xFFFFu);
}

class ConvertAqf32Test : public ::testing::Test {
protected:
    IN_TYPE*   arg_      = nullptr;
    qf32_t*    qf_ref_   = nullptr;
    OUT_TYPE*  int_ref_  = nullptr;
    OUT_TYPE*  int_test_ = nullptr;

    void SetUp() override {
        arg_      = AllocateAligned<IN_TYPE>(SIZE);
        qf_ref_   = AllocateAligned<qf32_t>(SIZE);
        int_ref_  = AllocateAligned<OUT_TYPE>(SIZE);
        int_test_ = AllocateAligned<OUT_TYPE>(SIZE);

        ASSERT_NE(arg_,      nullptr);
        ASSERT_NE(qf_ref_,   nullptr);
        ASSERT_NE(int_ref_,  nullptr);
        ASSERT_NE(int_test_, nullptr);

        // Fill arg_ with the same pattern as the legacy C harness:
        // arg[i] = (i << 8) ^ (0xffff & rand())
        uint32_t seed = 0x12345678u;
        for (int i = 0; i < SIZE; ++i) {
            uint16_t rnd = Rand16LCG(seed);
            arg_[i] = static_cast<IN_TYPE>(((i << 8) ^ (rnd & 0xFFFF)));
        }
    }

    void TearDown() override {
        free(arg_);
        free(qf_ref_);
        free(int_ref_);
        free(int_test_);
    }
};

/* Positive / typical flow test – validates HVX vs reference bit-for-bit */
TEST_F(ConvertAqf32Test, ValidConversionMatchesReference) {
    qhmath_hvx_aqf32_convert_ab_ref(arg_, qf_ref_, SIZE);
    qhmath_hvx_ab_convert_aqf32_ref(qf_ref_, int_ref_, SIZE);
    qhmath_hvx_ab_convert_aqf32(qf_ref_, int_test_, SIZE);
    // Bit-wise compare: 0 means match (same convention as the C test)
    int cmp = qhmath_hvx_cmp_b(int_ref_, int_test_, SIZE, 1);
    EXPECT_EQ(0, cmp) << "HVX conversion differs from reference.";
}

/* Additional typical flow test with a smaller subset to keep test fast */
TEST_F(ConvertAqf32Test, SubsetMatchesReference) {
    const int subset = 1024;
    qhmath_hvx_aqf32_convert_ab_ref(arg_, qf_ref_, subset);
    qhmath_hvx_ab_convert_aqf32_ref(qf_ref_, int_ref_, subset);
    qhmath_hvx_ab_convert_aqf32(qf_ref_, int_test_, subset);
    int cmp = qhmath_hvx_cmp_b(int_ref_, int_test_, subset, 1);
    EXPECT_EQ(0, cmp);
}

/* Boundary test – quick sanity check on first and last elements */

TEST_F(ConvertAqf32Test, BoundarySizeConversion) {
    // Re-run the full pipeline over SIZE and rely on the library compare
    qhmath_hvx_aqf32_convert_ab_ref(arg_, qf_ref_, SIZE);
    qhmath_hvx_ab_convert_aqf32_ref(qf_ref_, int_ref_, SIZE);
    qhmath_hvx_ab_convert_aqf32(qf_ref_, int_test_, SIZE);
    int cmp = qhmath_hvx_cmp_b(int_ref_, int_test_, SIZE, 1);
    EXPECT_EQ(0, cmp) << "Full-buffer compare reported mismatch at boundary size.";
}


/* Zero-size test – safe no-op using valid aligned pointers */
TEST(ConvertAqf32ZeroSize, ZeroSizeDoesNotCrash) {
    alignas(128) IN_TYPE  arg[1]      = {0};
    alignas(128) qf32_t   qf[1]       = {0};
    alignas(128) OUT_TYPE out_ref[1]  = {0};
    alignas(128) OUT_TYPE out_test[1] = {0};

    qhmath_hvx_aqf32_convert_ab_ref(arg, qf, 0);
    qhmath_hvx_ab_convert_aqf32_ref(qf, out_ref, 0);
    qhmath_hvx_ab_convert_aqf32(qf, out_test, 0);

    int cmp = qhmath_hvx_cmp_b(out_ref, out_test, 0, 1);
    EXPECT_EQ(0, cmp);  // no work => compare succeeds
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
