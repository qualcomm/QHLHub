#if RUN_ON_HVX == 1

/**
 * GoogleTest migration for test_aw_convert_aqf16.c
 * Behavior mirrored:
 *  - Input pattern: -1024..1023 repeated
 *  - int32 -> qf16 (reference), then qf16 -> int32 (reference + intrinsic)
 *  - Compare with qhmath_hvx_cmp_w(...): returns 0 on match
 *  - Safe invalid-input tests; zero-size no-op
 */
#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68) && (__HEXAGON_ARCH__ < 79)

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>

#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
#include <math.h>

constexpr std::size_t SIZE = 65536 + 100;
using IN_TYPE  = int32_t;
using OUT_TYPE = int32_t;

/* Aligned buffer helper */
template <typename T>
class AlignedBuffer {
 public:
  explicit AlignedBuffer(std::size_t count) : ptr_(nullptr), count_(count) {
    if (posix_memalign(&ptr_, 128, count_ * sizeof(T)) != 0) { ptr_ = nullptr; }
  }
  ~AlignedBuffer() { std::free(ptr_); }
  T* get() const { return static_cast<T*>(ptr_); }
  std::size_t size() const { return count_; }
  AlignedBuffer(const AlignedBuffer&) = delete;
  AlignedBuffer& operator=(const AlignedBuffer&) = delete;
  AlignedBuffer(AlignedBuffer&& other) noexcept : ptr_(other.ptr_), count_(other.count_) { other.ptr_ = nullptr; other.count_ = 0; }
  AlignedBuffer& operator=(AlignedBuffer&& other) noexcept {
    if (this != &other) { std::free(ptr_); ptr_ = other.ptr_; count_ = other.count_; other.ptr_ = nullptr; other.count_ = 0; }
    return *this;
  }
 private:
  void* ptr_;
  std::size_t count_;
};

class AwConvertAqf16Test : public ::testing::Test {
protected:
  void SetUp() override {
    arg_buf_     = std::make_unique<AlignedBuffer<IN_TYPE>>(SIZE);
    qf_ref_buf_  = std::make_unique<AlignedBuffer<qf16_t>>(SIZE);
    int_ref_buf_ = std::make_unique<AlignedBuffer<OUT_TYPE>>(SIZE);
    int_test_buf_= std::make_unique<AlignedBuffer<OUT_TYPE>>(SIZE);

    ASSERT_NE(arg_buf_->get(), nullptr);
    ASSERT_NE(qf_ref_buf_->get(), nullptr);
    ASSERT_NE(int_ref_buf_->get(), nullptr);
    ASSERT_NE(int_test_buf_->get(), nullptr);

    // Fill input: -1024..1023 repeated
    int32_t k = -1024;
    for (std::size_t i = 0; i < SIZE; ++i) {
      arg_buf_->get()[i] = k++;
      if (k == 1024) k = -1024;
    }
  }

  std::unique_ptr<AlignedBuffer<IN_TYPE>>  arg_buf_;
  std::unique_ptr<AlignedBuffer<qf16_t>>   qf_ref_buf_;
  std::unique_ptr<AlignedBuffer<OUT_TYPE>> int_ref_buf_;
  std::unique_ptr<AlignedBuffer<OUT_TYPE>> int_test_buf_;
};

/* Positive / typical flow */
TEST_F(AwConvertAqf16Test, MatchesReferenceImplementation) {
  qhmath_hvx_aqf16_convert_aw_ref(arg_buf_->get(), qf_ref_buf_->get(), static_cast<int>(SIZE));
  qhmath_hvx_aw_convert_aqf16_ref(qf_ref_buf_->get(), int_ref_buf_->get(), static_cast<int>(SIZE));
  qhmath_hvx_aw_convert_aqf16(qf_ref_buf_->get(), int_test_buf_->get(), static_cast<int>(SIZE));

  int cmp_result = qhmath_hvx_cmp_w(int_ref_buf_->get(), int_test_buf_->get(), static_cast<int>(SIZE), 1);
  EXPECT_EQ(0, cmp_result) << "Conversion qf16 -> int32 mismatches reference implementation";
}

/* Invalid-input: null pointers with size=0 (safe) */
TEST(AwConvertAqf16InvalidTest, NullPointersZeroSize) {
  qhmath_hvx_aw_convert_aqf16(nullptr, nullptr, 0);
  qhmath_hvx_aw_convert_aqf16_ref(nullptr, nullptr, 0);
  SUCCEED();
}

/* Zero-size with non-null buffers: no-op */
TEST_F(AwConvertAqf16Test, ZeroSize) {
  qhmath_hvx_aw_convert_aqf16(qf_ref_buf_->get(), int_test_buf_->get(), 0);
  qhmath_hvx_aw_convert_aqf16_ref(qf_ref_buf_->get(), int_ref_buf_->get(), 0);
  SUCCEED();
}

/* Boundary single element */
TEST(AwConvertAqf16BoundaryTest, SingleElement) {
  AlignedBuffer<IN_TYPE>  arg(1);
  AlignedBuffer<qf16_t>   qf_ref(1);
  AlignedBuffer<OUT_TYPE> int_ref(1);
  AlignedBuffer<OUT_TYPE> int_test(1);

  ASSERT_NE(arg.get(),     nullptr);
  ASSERT_NE(qf_ref.get(),  nullptr);
  ASSERT_NE(int_ref.get(), nullptr);
  ASSERT_NE(int_test.get(),nullptr);

  arg.get()[0] = -1024;
  qhmath_hvx_aqf16_convert_aw_ref(arg.get(), qf_ref.get(), 1);
  qhmath_hvx_aw_convert_aqf16_ref(qf_ref.get(), int_ref.get(), 1);
  qhmath_hvx_aw_convert_aqf16(qf_ref.get(), int_test.get(), 1);

  int cmp = qhmath_hvx_cmp_w(int_ref.get(), int_test.get(), 1, 1);
  EXPECT_EQ(0, cmp) << "Single-element conversion mismatch";
}

/* Explicit main() */
int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#else
int main() { return 0; }
#endif
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
