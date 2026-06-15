#if RUN_ON_HVX == 1

/**=============================================================================
@file
 test_aqf16_convert_aub.cpp
@brief
 GoogleTest suite for qhmath_hvx_aqf16_convert_aub (uint8_t → qf16_t),
 migrated from the original C harness. Legacy behavior preserved:
  - SIZE = 65536 + 128
  - Input pattern: repeating -512..+511 (wrapped to uint8_t)
  - 128-byte aligned buffers
  - Whole-buffer comparison via qhmath_hvx_cmp_qf16
=============================================================================*/

#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68) && (__HEXAGON_ARCH__ < 79)

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdlib.h>  // posix_memalign

#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"

namespace {

constexpr int SIZE      = 65536 + 128;   // matches the legacy C test
constexpr int ALIGNMENT = 128;           // HVX-friendly alignment

// Simple aligned buffer wrapper (no GTest macros inside).
template <typename T>
class AlignedBuffer {
public:
  explicit AlignedBuffer(std::size_t count) : ptr_(nullptr), count_(count) {
    std::size_t bytes = count_ * sizeof(T);
    int rc = posix_memalign(&ptr_, ALIGNMENT, bytes);
    if (rc == 0 && ptr_ != nullptr) {
      std::memset(ptr_, 0, bytes);
    } else {
      ptr_ = nullptr; // caller will ASSERT on ptr_ later
    }
  }
  ~AlignedBuffer() { std::free(ptr_); }
  T*        get()  const { return static_cast<T*>(ptr_); }
  std::size_t size() const { return count_; }

private:
  void*        ptr_;
  std::size_t  count_;
};

} // namespace

// Test fixture — common setup/teardown.
class Aqf16ConvertAubTest : public ::testing::Test {
protected:
  void SetUp() override {
    // Allocate aligned buffers for input and outputs.
    arg_     = std::make_unique<AlignedBuffer<uint8_t>>(SIZE);
    qf_ref_  = std::make_unique<AlignedBuffer<qf16_t>>(SIZE);
    qf_test_ = std::make_unique<AlignedBuffer<qf16_t>>(SIZE);

    ASSERT_NE(arg_->get(),    nullptr);
    ASSERT_NE(qf_ref_->get(), nullptr);
    ASSERT_NE(qf_test_->get(),nullptr);

    // Populate arg_ with the legacy repeating pattern -512..+511 (wrapped to uint8_t).
    int k = -512;
    for (int i = 0; i < SIZE; ++i) {
      arg_->get()[i] = static_cast<uint8_t>(k);
      ++k;
      if (k == 512) k = -512;
    }
  }

  // Buffers auto-free via AlignedBuffer destructor.
  std::unique_ptr<AlignedBuffer<uint8_t>> arg_;
  std::unique_ptr<AlignedBuffer<qf16_t>>  qf_ref_;
  std::unique_ptr<AlignedBuffer<qf16_t>>  qf_test_;
};

// Positive / typical flow — compare intrinsic vs reference on full SIZE.
TEST_F(Aqf16ConvertAubTest, MatchesReference) {
  // Reference conversion.
  qhmath_hvx_aqf16_convert_aub_ref(arg_->get(), qf_ref_->get(), static_cast<int>(SIZE));
  // Intrinsic HVX conversion.
  qhmath_hvx_aqf16_convert_aub     (arg_->get(), qf_test_->get(), static_cast<int>(SIZE));

  // Whole-buffer comparison; legacy test treats diff < 10.0 as failure.
  double diff = qhmath_hvx_cmp_qf16(qf_ref_->get(), qf_test_->get(), static_cast<int>(SIZE));
  EXPECT_GE(diff, 10.0) << "Conversion mismatch: diff = " << diff;
}

// Boundary — small HVX-aligned vector (64 qf16 elements = 128 bytes).
TEST(Boundary, SmallVectorHVXAligned) {
  const int count = 64;  // HVX-friendly block (qf16_t is 2 bytes → 128B)
  AlignedBuffer<uint8_t> arg(count);
  AlignedBuffer<qf16_t>  ref(count);
  AlignedBuffer<qf16_t>  test(count);

  ASSERT_NE(arg.get(),  nullptr);
  ASSERT_NE(ref.get(),  nullptr);
  ASSERT_NE(test.get(), nullptr);

  // Alternate extremes to exercise boundary behavior (0 and 255).
  for (int i = 0; i < count; ++i) {
    arg.get()[i] = (i & 1) ? 255u : 0u;
  }

  qhmath_hvx_aqf16_convert_aub_ref(arg.get(), ref.get(), count);
  qhmath_hvx_aqf16_convert_aub     (arg.get(), test.get(), count);

  // Whole-buffer comparison on an HVX-sized block.
  double diff = qhmath_hvx_cmp_qf16(ref.get(), test.get(), count);
  EXPECT_GE(diff, 10.0) << "Small HVX-aligned vector conversion mismatch: diff = " << diff;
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
