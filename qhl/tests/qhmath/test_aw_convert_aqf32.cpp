#if RUN_ON_HVX == 1

/**
 * GoogleTest migration for test_aw_convert_aqf32.c
 * Behavior mirrored:
 *  - Generate random int32 input
 *  - int32 -> qf32 (reference), then qf32 -> int32 (reference + intrinsic)
 *  - Compare with qhmath_hvx_cmp_w(...): returns 0 on match
 *  - Edge cases: size=0, size=1, null pointers (death if supported)
 */
#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68) && (__HEXAGON_ARCH__ < 79)

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <random>

extern "C" {
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
}

/* Aligned buffer wrapper using posix_memalign (no ASSERTs in ctor) */
template <typename T>
class AlignedBuffer {
 public:
  explicit AlignedBuffer(size_t count, size_t alignment = 128) : size_(count) {
    void* ptr = nullptr;
    if (posix_memalign(&ptr, alignment, sizeof(T) * count) != 0) {
      data_ = nullptr;
    } else {
      data_ = static_cast<T*>(ptr);
    }
  }
  ~AlignedBuffer() { std::free(data_); }
  T* get() const { return data_; }
  size_t size() const { return size_; }

  AlignedBuffer(const AlignedBuffer&) = delete;
  AlignedBuffer& operator=(const AlignedBuffer&) = delete;

  AlignedBuffer(AlignedBuffer&& other) noexcept : data_(other.data_), size_(other.size_) {
    other.data_ = nullptr;
    other.size_ = 0;
  }
  AlignedBuffer& operator=(AlignedBuffer&& other) noexcept {
    if (this != &other) {
      std::free(data_);
      data_ = other.data_;
      size_ = other.size_;
      other.data_ = nullptr;
      other.size_ = 0;
    }
    return *this;
  }

 private:
  T* data_ = nullptr;
  size_t size_ = 0;
};

/* Fill with deterministic random int32 values (legacy-like pattern) */
static void FillRandomInt32(int32_t* buf, size_t size) {
  std::mt19937 rng(0xdeadbeef);
  std::uniform_int_distribution<uint32_t> dist(0, 0xffffffff);
  for (size_t i = 0; i < size; ++i) {
    uint32_t rnd = dist(rng);
    buf[i] = static_cast<int32_t>((static_cast<uint32_t>(i) << 6) ^ (0xffff & rnd));
  }
}

class AwConvertAqf32Test : public ::testing::Test {
protected:
  void RunReferenceChain(const int32_t* arg, qf32_t* qf_ref, int32_t* int_ref, size_t size) {
    qhmath_hvx_aqf32_convert_aw_ref(const_cast<int32_t*>(arg), qf_ref, size);
    qhmath_hvx_aw_convert_aqf32_ref(qf_ref, int_ref, size);
  }
  void RunIntrinsic(const qf32_t* qf_ref, int32_t* int_test, size_t size) {
    qhmath_hvx_aw_convert_aqf32(const_cast<qf32_t*>(qf_ref), int_test, size);
  }
  /* Return true if buffers match (cmp_w == 0) */
  static bool BuffersMatch(const int32_t* a, const int32_t* b, size_t size) {
    return qhmath_hvx_cmp_w(const_cast<int32_t*>(a), const_cast<int32_t*>(b), size, 1) == 0;
  }
};

/* Positive case – large random buffer matches reference */
TEST_F(AwConvertAqf32Test, LargeRandomMatchesReference) {
  constexpr size_t kSize = 65536 + 100;
  AlignedBuffer<int32_t> arg_buf(kSize);
  AlignedBuffer<qf32_t>  qf_buf(kSize);
  AlignedBuffer<int32_t> int_ref_buf(kSize);
  AlignedBuffer<int32_t> int_test_buf(kSize);

  ASSERT_NE(arg_buf.get(), nullptr);
  ASSERT_NE(qf_buf.get(), nullptr);
  ASSERT_NE(int_ref_buf.get(), nullptr);
  ASSERT_NE(int_test_buf.get(), nullptr);

  FillRandomInt32(arg_buf.get(), kSize);
  RunReferenceChain(arg_buf.get(), qf_buf.get(), int_ref_buf.get(), kSize);
  RunIntrinsic(qf_buf.get(), int_test_buf.get(), kSize);

  EXPECT_TRUE(BuffersMatch(int_ref_buf.get(), int_test_buf.get(), kSize))
      << "Conversion qf32 -> int32 mismatches reference implementation.";
}

/* Boundary – size = 0: no-op and comparison succeeds */
TEST_F(AwConvertAqf32Test, ZeroSize) {
  constexpr size_t kSize = 0;
  int32_t* arg = nullptr;
  qf32_t*  qf  = nullptr;
  int32_t* int_ref  = nullptr;
  int32_t* int_test = nullptr;

  qhmath_hvx_aqf32_convert_aw_ref(arg, qf, kSize);
  qhmath_hvx_aw_convert_aqf32_ref(qf, int_ref, kSize);
  qhmath_hvx_aw_convert_aqf32(qf, int_test, kSize);

  EXPECT_TRUE(BuffersMatch(int_ref, int_test, kSize));
}

/* Boundary – single element matches reference (use value 0 for bit-exact round-trip) */
TEST_F(AwConvertAqf32Test, SingleElement) {
  constexpr size_t kSize = 1;
  AlignedBuffer<int32_t> arg_buf(kSize);
  AlignedBuffer<qf32_t>  qf_buf(kSize);
  AlignedBuffer<int32_t> int_ref_buf(kSize);
  AlignedBuffer<int32_t> int_test_buf(kSize);

  ASSERT_NE(arg_buf.get(), nullptr);
  ASSERT_NE(qf_buf.get(), nullptr);
  ASSERT_NE(int_ref_buf.get(), nullptr);
  ASSERT_NE(int_test_buf.get(), nullptr);

  arg_buf.get()[0] = 0;  // safe deterministic value for exact round-trip
  RunReferenceChain(arg_buf.get(), qf_buf.get(), int_ref_buf.get(), kSize);
  RunIntrinsic(qf_buf.get(), int_test_buf.get(), kSize);

  EXPECT_TRUE(BuffersMatch(int_ref_buf.get(), int_test_buf.get(), kSize));
}

/* Invalid input – null pointers with non-zero size: expect death if supported */
TEST_F(AwConvertAqf32Test, NullPointersNonZeroSize) {
#if defined(GTEST_HAS_DEATH_TEST) && GTEST_HAS_DEATH_TEST
  constexpr size_t kSize = 10;
  EXPECT_DEATH({ qhmath_hvx_aqf32_convert_aw_ref(nullptr, nullptr, kSize); }, ".*");
  EXPECT_DEATH({ qhmath_hvx_aw_convert_aqf32_ref(nullptr, nullptr, kSize); }, ".*");
  EXPECT_DEATH({ qhmath_hvx_aw_convert_aqf32(nullptr, nullptr, kSize); }, ".*");
#else
  SUCCEED();
#endif
}

/* Explicit main() to mirror legacy test entries */
int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#else
/* Non-HVX builds: provide a trivial main */
int main() { return 0; }
#endif
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
