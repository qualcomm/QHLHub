#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_aqf16_convert_aqf32.c:
 * -------------------------------------------------------
 * Original logic tested qhmath_hvx_aqf16_convert_aqf32 with:
 *   - Invalid inputs (none in original, but architecture guard retained)
 *   - Positive cases (valid arrays of size SIZE)
 *   - Typical flow (input values covering full 9‑bit mantissa range)
 *   - Boundary checks (full range wrap‑around, comparison threshold)
 *
 * Original macros/logic and replacements:
 *   - memalign() -> replaced by aligned_alloc() helper
 *   - printf() PASS/FAIL -> replaced by EXPECT_GE assertion
 *   - Single main() -> replaced by a TEST case
 *   - Architecture guard kept via #if to avoid compilation on unsupported HW
 */

#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <cstring>

/* Original project includes – keep them to link against the library under test */
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
#include <math.h>

/* Test constants (mirrored from the legacy file) */
#define TEST_SIZE (65536 + 100)   // every element in IN_TYPE
#define IN_TYPE   int32_t
#define OUT_TYPE  int32_t

/* Helper to allocate 128‑byte aligned memory (compatible with memalign) */
static void* aligned_alloc_128(std::size_t bytes) {
    void* ptr = nullptr;
#if defined(_WIN32) || defined(_WIN64)
    ptr = _aligned_malloc(bytes, 128);
#else
    if (posix_memalign(&ptr, 128, bytes) != 0) ptr = nullptr;
#endif
    return ptr;
}

/* Wrapper test case */
TEST(QhmathHvxAqf16ConvertAqf32, MatchesReferenceImplementation) {
    /* Allocate aligned buffers */
    IN_TYPE*   arg       = static_cast<IN_TYPE*>(aligned_alloc_128(sizeof(IN_TYPE) * TEST_SIZE));
    qf16_t*    qf16_ref  = static_cast<qf16_t*>(aligned_alloc_128(sizeof(qf16_t) * TEST_SIZE));
    qf16_t*    qf16_test = static_cast<qf16_t*>(aligned_alloc_128(sizeof(qf16_t) * TEST_SIZE));
    qf32_t*    qf32_ref  = static_cast<qf32_t*>(aligned_alloc_128(sizeof(qf32_t) * TEST_SIZE));
    qf32_t*    qf32_test = static_cast<qf32_t*>(aligned_alloc_128(sizeof(qf32_t) * TEST_SIZE));

    ASSERT_NE(arg, nullptr);
    ASSERT_NE(qf16_ref, nullptr);
    ASSERT_NE(qf16_test, nullptr);
    ASSERT_NE(qf32_ref, nullptr);
    ASSERT_NE(qf32_test, nullptr);

    /* Populate arg with the full 9‑bit mantissa range: -512 … 511 repeated */
    int k = -512;
    for (int i = 0; i < TEST_SIZE; ++i) {
        arg[i] = k;
        ++k;
        if (k == 512) k = -512;
    }

    /* Reference conversions */
    qhmath_hvx_aqf32_convert_aw_ref(arg, qf32_ref, TEST_SIZE);
    qhmath_hvx_aqf16_convert_aw_ref(arg, qf16_ref, TEST_SIZE);

    /* Test conversion: qf32 -> qf16 */
    qhmath_hvx_aqf16_convert_aqf32(qf32_ref, qf16_test, TEST_SIZE);

    /* Compare bit‑accurate results. The legacy test considered a pass when
       the comparison metric was >= 16.0 (i.e., no significant mismatch). */
    double cmp = qhmath_hvx_cmp_qf16(qf16_ref, qf16_test, TEST_SIZE);
    EXPECT_GE(cmp, 16.0) << "Conversion qf32 -> qf16 mismatches reference (cmp = " << cmp << ")";

    /* Clean‑up */
    free(arg);
    free(qf16_ref);
    free(qf16_test);
    free(qf32_ref);
    free(qf32_test);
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
