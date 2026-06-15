#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_aqf16_convert_auh.c:
 * -------------------------------------------------------
 * Original logic tested qhmath_hvx_aqf16_convert_auh and its reference
 * implementation with:
 *   - Positive case: valid uint16_t input array covering all 9‑bit mantissa values.
 *   - Comparison of the intrinsic result against the reference using
 *     qhmath_hvx_cmp_qf16 (expecting a similarity score >= 10.0).
 *
 * Original macros/logic and replacements:
 *   - Memory allocation & alignment -> std::aligned_alloc (wrapped in SetUp()).
 *   - Input generation loop -> FillInput() helper method.
 *   - Reference generation -> Direct call to qhmath_hvx_aqf16_convert_auh_ref().
 *   - Comparison -> EXPECT_GE( similarity, 10.0 ).
 *   - Invalid‑input checks (NULL pointers, zero size) -> added explicit tests.
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <cstdio>

// Hexagon‑specific headers (kept from the original test)
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"

#if __HEXAGON_ARCH__ >= 68
class Aqf16ConvertAuhTest : public ::testing::Test {
protected:
    static constexpr int SIZE = 65536 + 100;   // same as legacy macro
    using IN_TYPE  = uint16_t;
    using OUT_TYPE = qf16_t;                  // qf16_t is the output type in the original code

    IN_TYPE*  arg_;
    OUT_TYPE* ref_;
    OUT_TYPE* test_;

    // Helper to fill the input array exactly as the legacy test did.
    void FillInput() {
        int k = 0;
        for (int i = 0, j = 0; i < SIZE; ++i) {
            arg_[j++] = static_cast<IN_TYPE>(k++);
            if (k == 512) {
                k = 0;
            }
        }
    }

    void SetUp() override {
        // 128‑byte alignment matches the original memalign usage.
        arg_  = static_cast<IN_TYPE*>(aligned_alloc(128, sizeof(IN_TYPE) * SIZE));
        ref_  = static_cast<OUT_TYPE*>(aligned_alloc(128, sizeof(OUT_TYPE) * SIZE));
        test_ = static_cast<OUT_TYPE*>(aligned_alloc(128, sizeof(OUT_TYPE) * SIZE));

        ASSERT_NE(arg_, nullptr);
        ASSERT_NE(ref_, nullptr);
        ASSERT_NE(test_, nullptr);

        FillInput();
    }

    void TearDown() override {
        std::free(arg_);
        std::free(ref_);
        std::free(test_);
    }
};

/* Positive / typical flow test ------------------------------------------------*/
TEST_F(Aqf16ConvertAuhTest, MatchesReference) {
    // Generate reference and test results.
    qhmath_hvx_aqf16_convert_auh_ref(arg_, ref_, SIZE);
    qhmath_hvx_aqf16_convert_auh(arg_, test_, SIZE);

    // Compare bit‑accuracy; the legacy test considered a score >= 10.0 a PASS.
    double similarity = qhmath_hvx_cmp_qf16(ref_, test_, SIZE);
    EXPECT_GE(similarity, 10.0) << "Conversion mismatch: similarity = " << similarity;
}

/* Invalid‑input handling ------------------------------------------------------*/
TEST_F(Aqf16ConvertAuhTest, NullInputPointer) {
    // The functions are void; we only verify they do not crash.
    // Expect no fatal failures when passing nullptr arguments.
    EXPECT_NO_FATAL_FAILURE(qhmath_hvx_aqf16_convert_auh_ref(nullptr, ref_, SIZE));
    EXPECT_NO_FATAL_FAILURE(qhmath_hvx_aqf16_convert_auh(nullptr, test_, SIZE));
}

TEST_F(Aqf16ConvertAuhTest, NullOutputPointer) {
    EXPECT_NO_FATAL_FAILURE(qhmath_hvx_aqf16_convert_auh_ref(arg_, nullptr, SIZE));
    EXPECT_NO_FATAL_FAILURE(qhmath_hvx_aqf16_convert_auh(arg_, nullptr, SIZE));
}

TEST_F(Aqf16ConvertAuhTest, ZeroSize) {
    // With size == 0 the functions should effectively be no‑ops.
    EXPECT_NO_FATAL_FAILURE(qhmath_hvx_aqf16_convert_auh_ref(arg_, ref_, 0));
    EXPECT_NO_FATAL_FAILURE(qhmath_hvx_aqf16_convert_auh_ref(arg_, test_, 0));
}

/* Boundary conditions ----------------------------------------------------------*/
// The original test already exercised the full range of 9‑bit mantissa values.
// Additional explicit boundary checks are not required beyond the above.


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
