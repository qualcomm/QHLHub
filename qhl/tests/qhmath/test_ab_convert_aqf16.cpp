#if RUN_ON_HVX == 1

#if __HEXAGON_ARCH__ >= 68

/**
 * GoogleTest for qhmath_hvx_ab_convert_aqf16 (DSP-safe)
 * - Adds __HEXAGON_ARCH__ guard to match legacy C test
 * - Disables nullptr tests (undefined for HVX on DSP; can crash)
 * - Uses 128-byte aligned buffers (friendly to HVX)
 * - Zero-size test uses valid aligned pointers with size == 0 (no deref)
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
#include <math.h>

constexpr int SIZE = 65536 + 100;  // same as legacy test

using IN_TYPE = int8_t;
using OUT_TYPE = int8_t;
using QF_TYPE = qf16_t;

/* Helper to fill the input buffer with the cyclic pattern from the legacy test */
static void FillInputBuffer(IN_TYPE* buf, int size) {
    int k = -1024;
    for (int i = 0; i < size; ++i) {
        buf[i] = static_cast<IN_TYPE>(k);
        ++k;
        if (k == 1024) k = -1024;
    }
}

/* Fixture that allocates aligned buffers once per test */
class AbConvertAqf16Test : public ::testing::Test {
protected:
    IN_TYPE*  arg_;
    QF_TYPE*  qf_ref_;
    OUT_TYPE* int_ref_;
    OUT_TYPE* int_test_;

    void SetUp() override {
        // 128-byte alignment matches the original test requirements
        ASSERT_EQ(0, posix_memalign(reinterpret_cast<void**>(&arg_),     128, sizeof(IN_TYPE) * SIZE));
        ASSERT_EQ(0, posix_memalign(reinterpret_cast<void**>(&qf_ref_),  128, sizeof(QF_TYPE) * SIZE));
        ASSERT_EQ(0, posix_memalign(reinterpret_cast<void**>(&int_ref_), 128, sizeof(OUT_TYPE) * SIZE));
        ASSERT_EQ(0, posix_memalign(reinterpret_cast<void**>(&int_test_),128, sizeof(OUT_TYPE) * SIZE));
        FillInputBuffer(arg_, SIZE);
    }

    void TearDown() override {
        free(arg_);
        free(qf_ref_);
        free(int_ref_);
        free(int_test_);
    }

    /* Runs the full conversion pipeline and returns the result of the bit-wise compare */
    int RunAndCompare() {
        // Reference conversion: int8 -> qf16
        qhmath_hvx_aqf16_convert_ab_ref(arg_, qf_ref_, SIZE);
        // Reference conversion: qf16 -> int8
        qhmath_hvx_ab_convert_aqf16_ref(qf_ref_, int_ref_, SIZE);
        // Intrinsic conversion: qf16 -> int8
        qhmath_hvx_ab_convert_aqf16(qf_ref_, int_test_, SIZE);
        // Bit-wise compare (0 == match)
        return qhmath_hvx_cmp_b(int_ref_, int_test_, SIZE, 1);
    }
};

/* Positive / typical flow test */
TEST_F(AbConvertAqf16Test, MatchesReference) {
    int cmp = RunAndCompare();
    EXPECT_EQ(0, cmp) << "Intrinsic conversion mismatched reference implementation.";
}

/* Additional typical flow test with a smaller random subset to keep test fast */
TEST_F(AbConvertAqf16Test, SubsetMatchesReference) {
    const int subset = 1024;
    // Re-use the already allocated buffers but limit the operation range
    qhmath_hvx_aqf16_convert_ab_ref(arg_, qf_ref_, subset);
    qhmath_hvx_ab_convert_aqf16_ref(qf_ref_, int_ref_, subset);
    qhmath_hvx_ab_convert_aqf16(qf_ref_, int_test_, subset);
    int cmp = qhmath_hvx_cmp_b(int_ref_, int_test_, subset, 1);
    EXPECT_EQ(0, cmp);
}

/* Boundary case: zero size should produce a match (no work performed, no crash) */
TEST(AbConvertAqf16ZeroSize, ZeroSizeDoesNotCrash) {
    // Use valid aligned pointers even with size == 0 to avoid undefined behaviour
    alignas(128) IN_TYPE   arg[1]     = {0};
    alignas(128) QF_TYPE   qf[1]      = {};
    alignas(128) OUT_TYPE  out_ref[1] = {0};
    alignas(128) OUT_TYPE  out_test[1]= {0};

    // The reference and intrinsic functions should handle size == 0 gracefully
    qhmath_hvx_aqf16_convert_ab_ref(arg, qf, 0);
    qhmath_hvx_ab_convert_aqf16_ref(qf, out_ref, 0);
    qhmath_hvx_ab_convert_aqf16(qf, out_test, 0);

    // Comparison on empty buffers should return 0 (match)
    int cmp = qhmath_hvx_cmp_b(out_ref, out_test, 0, 1);
    EXPECT_EQ(0, cmp);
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
