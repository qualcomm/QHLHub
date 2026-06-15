#if RUN_ON_HVX == 1

#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstddef>
#include <cstdint>
#include <cmath>
#include <cstring>   // memset
#include <stdlib.h>  // posix_memalign

extern "C" {
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
#include <math.h>
}

// Constants matching the legacy C harness
static const int SIZE = 65536 + 100;  // element count

// Test fixture handling allocation/deallocation of aligned buffers.
class AhConvertAqf16Test : public ::testing::Test {
protected:
  using IN_TYPE  = int16_t;
  using OUT_TYPE = int16_t;

  IN_TYPE*   arg     = nullptr;  // input int16 array
  qf16_t*    qf_ref  = nullptr;  // intermediate Qfloat representation
  OUT_TYPE*  int_ref = nullptr;  // reference int16 result
  OUT_TYPE*  int_test= nullptr;  // intrinsic int16 result

  void SetUp() override {
    // Allocate 128‑byte aligned memory (portable on Hexagon via posix_memalign)
    void* p = nullptr;

    ASSERT_EQ(0, posix_memalign(&p, 128, sizeof(IN_TYPE) * SIZE));
    arg = static_cast<IN_TYPE*>(p);
    ASSERT_NE(arg, nullptr);

    p = nullptr;
    ASSERT_EQ(0, posix_memalign(&p, 128, sizeof(qf16_t) * SIZE));
    qf_ref = static_cast<qf16_t*>(p);
    ASSERT_NE(qf_ref, nullptr);

    p = nullptr;
    ASSERT_EQ(0, posix_memalign(&p, 128, sizeof(OUT_TYPE) * SIZE));
    int_ref = static_cast<OUT_TYPE*>(p);
    ASSERT_NE(int_ref, nullptr);

    p = nullptr;
    ASSERT_EQ(0, posix_memalign(&p, 128, sizeof(OUT_TYPE) * SIZE));
    int_test = static_cast<OUT_TYPE*>(p);
    ASSERT_NE(int_test, nullptr);

    // Fill arg with the cyclic legacy pattern: -1024..1023 repeating.
    int k = -1024;
    for (int i = 0; i < SIZE; ++i) {
      arg[i] = static_cast<IN_TYPE>(k);
      ++k;
      if (k == 1024) k = -1024;
    }

    // Zero-initialize outputs for predictability
    std::memset(qf_ref,  0, sizeof(qf16_t) * SIZE);
    std::memset(int_ref, 0, sizeof(OUT_TYPE) * SIZE);
    std::memset(int_test,0, sizeof(OUT_TYPE) * SIZE);
  }

  void TearDown() override {
    std::free(arg);
    std::free(qf_ref);
    std::free(int_ref);
    std::free(int_test);
  }
};

// Positive / typical flow test – matches the legacy C harness behaviour.
TEST_F(AhConvertAqf16Test, ValidConversion) {
  // Generate Qfloat reference data from the int16 input.
  qhmath_hvx_aqf16_convert_ah_ref(arg, qf_ref, SIZE);

  // Convert Qfloat to int16 using both reference and intrinsic code.
  qhmath_hvx_ah_convert_aqf16_ref(qf_ref, int_ref, SIZE);
  qhmath_hvx_ah_convert_aqf16(qf_ref, int_test, SIZE);

  // Compare the two int16 results; 0 means match.
  int cmp_result = qhmath_hvx_cmp_h(int_ref, int_test, SIZE, 1);
  EXPECT_EQ(0, cmp_result) << "Intrinsic conversion mismatched reference output.";
}

// Edge case: zero length – no-op; ensure no writes via sentinels.
TEST_F(AhConvertAqf16Test, ZeroSize) {
  // Seed a small region with a sentinel to ensure no writes occur.
  for (int i = 0; i < 4; ++i) {
    int_ref[i]  = static_cast<OUT_TYPE>(-12345);
    int_test[i] = static_cast<OUT_TYPE>(-12345);
  }

  qhmath_hvx_aqf16_convert_ah_ref(arg, qf_ref, 0);
  qhmath_hvx_ah_convert_aqf16_ref(qf_ref, int_ref, 0);
  qhmath_hvx_ah_convert_aqf16(qf_ref, int_test, 0);

  for (int i = 0; i < 4; ++i) {
    EXPECT_EQ(int_ref[i],  static_cast<OUT_TYPE>(-12345));
    EXPECT_EQ(int_test[i], static_cast<OUT_TYPE>(-12345));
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
