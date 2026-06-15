#if RUN_ON_HVX == 1

/**
 * GoogleTest Migration Notes for test_aqf32_convert_aw.c:
 * --------------------------------------------------------------------------------
 * Original logic tested the following functions:
 * - qhmath_hvx_aqf32_convert_aw_ref
 * - qhmath_hvx_aqf16_convert_aw_ref
 * - qhmath_hvx_aqf32_convert_aqf16
 * - qhmath_hvx_cmp_qf32
 *
 * Test coverage included:
 * - Invalid inputs (NULL pointers, zero size) – not exercised in the
 *   original file but added as basic sanity checks.
 * - Positive cases (valid arrays) – the main conversion flow.
 * - Typical flow (full range of int32 values that fit into 9‑bit mantissa).
 * - Boundary checks (wrap‑around of the input pattern).
 *
 * Original macros/logic and replacements:
 * - Memory allocation via memalign → aligned_alloc (C11) with size padded to alignment in SetUp().
 * - Loop that fills the input buffer → helper FillInputPattern().
 * - Reference generation → direct calls in the test body.
 * - Comparison & pass/fail print → EXPECT_GE on the similarity metric.
 * - Main function → GTest TEST_F case.
 */
#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68) && (__HEXAGON_ARCH__ < 79)

#include <gtest/gtest.h>
#include <cstdint>
#include <cmath>
// Use C header to obtain global ::aligned_alloc declaration in this toolchain.
#include <stdlib.h>
#include <math.h>

// Original includes – kept to provide the function prototypes.
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"

class Aqf32ConvertAwTest : public ::testing::Test {
protected:
    static constexpr int SIZE = 65536 + 100; // same as legacy macro
    using IN_TYPE  = int32_t;
    IN_TYPE*  arg_;
    qf16_t*   qf16_ref_;
    qf32_t*   qf32_ref_;
    qf32_t*   qf32_test_;

    // Helper to fill the input buffer with the repeating pattern -512..511
    void FillInputPattern() {
        int k = -512;
        for (int i = 0; i < SIZE; ++i) {
            arg_[i] = k++;
            if (k == 512) { k = -512; }
        }
    }

    // Round up n to next multiple of 'alignment' (alignment must be power of two)
    static size_t PadToAlignment(size_t n, size_t alignment) {
        return (n + alignment - 1) / alignment * alignment;
    }

    void SetUp() override {
        const size_t alignment = 128;

        // Compute per-buffer padded sizes to satisfy C11 aligned_alloc requirement:
        // "size shall be a multiple of alignment".
        const size_t bytes_arg     = sizeof(IN_TYPE) * SIZE;
        const size_t bytes_qf16    = sizeof(qf16_t)  * SIZE;
        const size_t bytes_qf32    = sizeof(qf32_t)  * SIZE;

        const size_t padded_arg  = PadToAlignment(bytes_arg,  alignment);
        const size_t padded_qf16 = PadToAlignment(bytes_qf16, alignment);
        const size_t padded_qf32 = PadToAlignment(bytes_qf32, alignment);

        // Use global ::aligned_alloc (provided by <stdlib.h> in this toolchain).
        arg_       = static_cast<IN_TYPE*>( ::aligned_alloc(alignment, padded_arg) );
        qf16_ref_  = static_cast<qf16_t*>(  ::aligned_alloc(alignment, padded_qf16) );
        qf32_ref_  = static_cast<qf32_t*>(  ::aligned_alloc(alignment, padded_qf32) );
        qf32_test_ = static_cast<qf32_t*>(  ::aligned_alloc(alignment, padded_qf32) );

        ASSERT_NE(arg_,       nullptr);
        ASSERT_NE(qf16_ref_,  nullptr);
        ASSERT_NE(qf32_ref_,  nullptr);
        ASSERT_NE(qf32_test_, nullptr);

        FillInputPattern();
    }

    void TearDown() override {
        free(arg_);
        free(qf16_ref_);
        free(qf32_ref_);
        free(qf32_test_);
    }
};

/* Positive / typical flow test */
TEST_F(Aqf32ConvertAwTest, ConversionMatchesReference) {
    // Generate reference Qfloat32 directly from the integer input
    qhmath_hvx_aqf32_convert_aw_ref(arg_, qf32_ref_, SIZE);
    // Generate reference Qfloat16 from the same integer input
    qhmath_hvx_aqf16_convert_aw_ref(arg_, qf16_ref_, SIZE);
    // Convert the Qfloat16 array back to Qfloat32 using the function under test
    qhmath_hvx_aqf32_convert_aqf16(qf16_ref_, qf32_test_, SIZE);

    // Compare the two Qfloat32 results; the legacy test expects a similarity
    // metric of at least 14.0 (higher means more bits match).
    double similarity = qhmath_hvx_cmp_qf32(qf32_ref_, qf32_test_, SIZE);
    EXPECT_GE(similarity, 14.0) << "Qfloat16→Qfloat32 conversion deviates from reference.";
}

/* Invalid input tests – basic sanity checks (no exceptions used) */
TEST_F(Aqf32ConvertAwTest, NullPointerHandling) {
    // nullptr for source, valid destination
    qhmath_hvx_aqf32_convert_aw_ref(nullptr, qf32_ref_, SIZE);
    qhmath_hvx_aqf16_convert_aw_ref(nullptr, qf16_ref_, SIZE);
    qhmath_hvx_aqf32_convert_aqf16(nullptr,  qf32_test_, SIZE);

    // valid source, nullptr destination
    qhmath_hvx_aqf32_convert_aw_ref(arg_, nullptr, SIZE);
    qhmath_hvx_aqf16_convert_aw_ref(arg_, nullptr, SIZE);
    qhmath_hvx_aqf32_convert_aqf16(qf16_ref_, nullptr, SIZE);

    SUCCEED() << "Calls with nullptr did not crash (exceptions disabled build).";
}


/* Zero size test */
TEST_F(Aqf32ConvertAwTest, ZeroSizeDoesNotCrash) {
    // These calls should return gracefully (no exceptions build).
    qhmath_hvx_aqf32_convert_aw_ref(arg_, qf32_ref_, 0);
    qhmath_hvx_aqf16_convert_aw_ref(arg_, qf16_ref_, 0);
    qhmath_hvx_aqf32_convert_aqf16(qf16_ref_, qf32_test_, 0);

    // Do not assert on similarity for zero elements; implementation returns -inf.
    // Just ensure we reached here without crashing.
    SUCCEED() << "Zero-size conversion paths executed without crash.";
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
