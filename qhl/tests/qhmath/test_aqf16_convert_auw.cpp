#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_aqf16_convert_auw.c:
 * -------------------------------------------------------
 * Original logic tested qhmath_hvx_aqf16_convert_auw (and its reference
 * implementation) with:
 *   - Positive case (valid input array covering all 9‑bit mantissa values)
 *   - Comparison of the intrinsic result against the reference using
 *     qhmath_hvx_cmp_qf16()
 *
 * Original macros/logic and replacements:
 *   - memalign()          -> posix_memalign() wrapped in a helper
 *   - Manual loops        -> C++ lambda GenerateInput()
 *   - printf() checks    -> GTest EXPECT_* assertions
 *   - Single main()       -> multiple TEST cases
 *
 * The test suite below reproduces the same coverage:
 *   • Valid conversion test (matches reference)
 *   • Invalid‑input tests (nullptr arguments, zero size) – they simply
 *     verify that the functions can be called without crashing.
 */

#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68) && (__HEXAGON_ARCH__ < 79)

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>

// ---------------------------------------------------------------------------
// Include the original headers required for the functions under test.
// Adjust the include paths as needed for your build environment.
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
#include <math.h>

// ---------------------------------------------------------------------------
// Test constants (mirroring the original test file)
constexpr int SIZE = 65536 + 100;   // every element in IN_TYPE
using IN_TYPE  = uint32_t;
using OUT_TYPE = uint32_t;

// ---------------------------------------------------------------------------
// Helper to allocate 128‑byte aligned memory (compatible with the original
// memalign usage).
template <typename T>
static T* AlignedAlloc(std::size_t count) {
    void* ptr = nullptr;
    // posix_memalign requires the alignment to be a power of two and a multiple of sizeof(void*)
    if (posix_memalign(&ptr, 128, count * sizeof(T)) != 0) {
        return nullptr;
    }
    return static_cast<T*>(ptr);
}

// ---------------------------------------------------------------------------
// Generates the input pattern used by the legacy test:
//   0,1,2,…,511,0,1,2,… (repeating every 512 values)
static void GenerateInput(IN_TYPE* arg, int size) {
    int k = 0;
    for (int i = 0; i < size; ++i) {
        arg[i] = static_cast<IN_TYPE>(k);
        ++k;
        if (k == 512) k = 0;
    }
}

// ---------------------------------------------------------------------------
// Fixture that prepares the buffers used by the conversion tests.
class Aqf16ConvertAuwTest : public ::testing::Test {
protected:
    qf16_t* qf_ref  = nullptr;
    qf16_t* qf_test = nullptr;
    IN_TYPE* arg   = nullptr;

    void SetUp() override {
        arg   = AlignedAlloc<IN_TYPE>(SIZE);
        qf_ref  = AlignedAlloc<qf16_t>(SIZE);
        qf_test = AlignedAlloc<qf16_t>(SIZE);
        ASSERT_NE(arg, nullptr);
        ASSERT_NE(qf_ref, nullptr);
        ASSERT_NE(qf_test, nullptr);

        GenerateInput(arg, SIZE);
    }

    void TearDown() override {
        free(arg);
        free(qf_ref);
        free(qf_test);
    }
};

// ---------------------------------------------------------------------------
// Positive / typical flow test – validates that the intrinsic conversion
// matches the reference implementation.
TEST_F(Aqf16ConvertAuwTest, ValidConversionMatchesReference) {
    // Run reference and intrinsic implementations
    qhmath_hvx_aqf16_convert_auw_ref(arg, qf_ref, SIZE);
    qhmath_hvx_aqf16_convert_auw(arg, qf_test, SIZE);

    // Compare the two results. The original test considered a mismatch when
    // the comparison metric was < 10.0, therefore a PASS condition is
    // metric >= 10.0.
    double cmp_val = qhmath_hvx_cmp_qf16(qf_ref, qf_test, SIZE);
    EXPECT_GE(cmp_val, 10.0) << "Conversion mismatch: metric = " << cmp_val;
}

// ---------------------------------------------------------------------------
// Invalid‑input tests – ensure the functions can be invoked with null pointers
// or zero length without causing a crash. The functions return void, so we only
// check that no fatal failure occurs.
TEST(Aqf16ConvertAuwInvalid, NullInputPointer) {
    // nullptr for arg, valid output buffers
    qf16_t* out_ref  = AlignedAlloc<qf16_t>(SIZE);
    qf16_t* out_test = AlignedAlloc<qf16_t>(SIZE);
    ASSERT_NE(out_ref, nullptr);
    ASSERT_NE(out_test, nullptr);

    EXPECT_NO_FATAL_FAILURE(qhmath_hvx_aqf16_convert_auw_ref(nullptr, out_ref, SIZE));
    EXPECT_NO_FATAL_FAILURE(qhmath_hvx_aqf16_convert_auw(nullptr, out_test, SIZE));

    free(out_ref);
    free(out_test);
}

TEST(Aqf16ConvertAuwInvalid, NullOutputPointer) {
    IN_TYPE* in = AlignedAlloc<IN_TYPE>(SIZE);
    ASSERT_NE(in, nullptr);
    GenerateInput(in, SIZE);

    EXPECT_NO_FATAL_FAILURE(qhmath_hvx_aqf16_convert_auw_ref(in, nullptr, SIZE));
    EXPECT_NO_FATAL_FAILURE(qhmath_hvx_aqf16_convert_auw(in, nullptr, SIZE));

    free(in);
}

TEST(Aqf16ConvertAuwInvalid, ZeroSize) {
    IN_TYPE* in = AlignedAlloc<IN_TYPE>(SIZE);
    qf16_t* out = AlignedAlloc<qf16_t>(SIZE);
    ASSERT_NE(in, nullptr);
    ASSERT_NE(out, nullptr);
    GenerateInput(in, SIZE);

    // Size == 0 should be a no‑op; we just verify that the calls do not crash.
    EXPECT_NO_FATAL_FAILURE(qhmath_hvx_aqf16_convert_auw_ref(in, out, 0));
    EXPECT_NO_FATAL_FAILURE(qhmath_hvx_aqf16_convert_auw(in, out, 0));

    free(in);
    free(out);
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
