#if RUN_ON_HVX == 1


/**
 * GoogleTest Migration Notes for test_exp_af.c:
 * ---------------------------------------------
 * Original logic tested qhmath_hvx_exp_af with:
 * - Invalid inputs (NULL pointers, zero size)
 * - Positive case (valid arrays, full length)
 * - Typical flow (vector lengths 1..ARR_LEN)
 * - Boundary checks (length = 0, length = ARR_LEN)
 *
 * Replacements:
 * - Deterministic SetUp() input generation
 * - Explicit invalid-case loop (ADSP-safe)
 * - Reference via std::expf, relative tolerance 0.01%
 */
#if __HEXAGON_ARCH__ >= 68
#include <gtest/gtest.h>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <random>
#include <vector>
#include "qhmath_hvx.h"  // function under test
#include "qhblas_test.h" // ARR_LEN

namespace {

struct TestInvalidCase {
  const float* input_arr;
  float* output;
  uint32_t length;
  int32_t expect_res;
};

class ExpAfTest : public ::testing::Test {
protected:
  static constexpr uint32_t kArrLen = ARR_LEN;

  struct Range { float lo; float hi; };

  // Keep in-class constexpr initializers (required in C++11/14)
  static constexpr Range kRanges[] = {
    {-10.0f, -5.0f},
    {-5.0f,   0.0f},
    { 0.0f,   5.0f},
    { 5.0f,  10.0f}
  };

  static constexpr size_t kRangeCount =
      sizeof(kRanges) / sizeof(kRanges[0]);

  std::vector<float> input_arr_;
  std::vector<float> output_;
  std::vector<float> ref_output_;
  std::mt19937 rng_;
  static constexpr float kTolerancePercent = 0.01f;

  void SetUp() override {
    rng_.seed(0xDEADBEEF);
    input_arr_.resize(kArrLen);
    output_.resize(kArrLen);
    ref_output_.resize(kArrLen);
    FillInputWithRandomValues();
    GenerateReference();
  }

  void FillInputWithRandomValues() {
    std::uniform_int_distribution<size_t> pick(0, kRangeCount - 1);
    for (uint32_t i = 0; i < kArrLen; ++i) {
      const Range& r = kRanges[pick(rng_)];
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      input_arr_[i] = dist(rng_);
    }
  }

  void GenerateReference() {
    for (uint32_t i = 0; i < kArrLen; ++i) {
      ref_output_[i] = std::expf(input_arr_[i]);
    }
  }

  static float AbsoluteTolerance(float ref) {
    return std::fabs(ref) * (kTolerancePercent / 100.0f);
  }

  const std::vector<TestInvalidCase> invalid_cases_ = {
    {nullptr, nullptr, 0, -1},
    {input_arr_.data(), nullptr, kArrLen, -1},
    {input_arr_.data(), nullptr, 0, -1},
    {nullptr, output_.data(), kArrLen, -1},
    {nullptr, output_.data(), 0, -1},
    {nullptr, nullptr, kArrLen, -1},
    {nullptr, nullptr, 0, -1},
    {input_arr_.data(), output_.data(), kArrLen, 0} // valid case
  };
};

// -------------------------------------------------------------------------
// Out-of-class definitions for constexpr static members (NO initializers).
// These provide storage when ODR-used so Hexagon/CDSP loader can relocate.
// -------------------------------------------------------------------------
constexpr ExpAfTest::Range ExpAfTest::kRanges[];   // no initializer here
constexpr size_t          ExpAfTest::kRangeCount;  // no initializer here

} // namespace

TEST_F(ExpAfTest, InvalidInputs) {
  for (size_t idx = 0; idx + 1 < invalid_cases_.size(); ++idx) {
    const auto& c = invalid_cases_[idx];
#if defined(RUN_ON_ADSP)
    if ((c.input_arr == nullptr ||
         c.output == nullptr) && c.length != 0) {
      continue; // skip risky invalid-pointer cases on ADSP
    }
#endif
    int32_t ret = qhmath_hvx_exp_af(const_cast<float*>(c.input_arr),
                                    c.output, c.length);
    EXPECT_EQ(ret, c.expect_res) << "Failed at case index " << idx;
  }
}

TEST_F(ExpAfTest, Accuracy) {
  int32_t ret = qhmath_hvx_exp_af(input_arr_.data(), output_.data(), kArrLen);
  EXPECT_EQ(ret, 0);
  for (uint32_t len = 1; len <= kArrLen; ++len) {
    std::fill(output_.begin(), output_.end(), 0.0f);
    ret = qhmath_hvx_exp_af(input_arr_.data(), output_.data(), len);
    EXPECT_EQ(ret, 0) << "Return value mismatch for length " << len;
    for (uint32_t i = 0; i < len; ++i) {
      const float ref = ref_output_[i];
      const float got = output_[i];
      const float abs_tol = AbsoluteTolerance(ref);
      EXPECT_NEAR(got, ref, abs_tol)
        << "Mismatch at index " << i << " (len=" << len << ")\n"
        << " input = " << input_arr_[i] << "\n"
        << " expected = " << ref << "\n"
        << " actual = " << got;
    }
  }
}

int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif

#else

/**
 * GoogleTest Migration Notes for test_exp_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_exp_af (vector exponential) with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (special floating‑point values)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> Manual copy of spec_value[] into the first
 *                                 elements of the input array.
 *   - TEST_AF3_INIT_INPUT      -> fill_random() helper that populates the
 *                                 remainder of the input array with values from
 *                                 ranges0[].
 *   - TEST_GEN_REF_AF3(qhmath_exp_f) -> generate_ref() helper that computes
 *                                 reference results using the scalar qhmath_exp_f().
 *   - TEST_EXEC_PARAM_AF3 / TEST_EXEC_ACC_AF3 -> Direct calls to
 *                                 qhmath_exp_af() with EXPECT_EQ / EXPECT_NEAR
 *                                 checks.
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <cstring>

#include "qhmath.h"          // Declaration of qhmath_exp_af and qhmath_exp_f

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper data structures and constants                                        */
/* -------------------------------------------------------------------------- */

struct range0 {
    float lo;   // Lowest value
    float hi;   // Highest value
};

static const range0 ranges0[] = {
    { -200.0f, -38.5f },
    { -38.5f,   0.0f },
    {  0.0f,  38.5f },
    { 38.5f,  200.0f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

static const float spec_value[] = {
    0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN
};

static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);

/* -------------------------------------------------------------------------- */
/* Simple random filler (deterministic for reproducibility)                    */
/* -------------------------------------------------------------------------- */
static void fill_random(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range0 &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generator using the scalar implementation                         */
/* -------------------------------------------------------------------------- */
static void generate_ref(const float *input, float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = qhmath_exp_f(input[i]);   // scalar reference
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds buffers that are reused across tests                    */
/* -------------------------------------------------------------------------- */
class ExpAFTest : public ::testing::Test {
protected:
    // The original code uses float_a8_t; for the purpose of the test we treat it
    // as a plain float array because the API is compatible with float*.
    float input_data[ARR_LEN];
    float output_data[ARR_LEN];
    float ref_data[ARR_LEN];

    void SetUp() override {
        // Initialise the first NUM_SPEC_VALUE elements with the special values.
        for (size_t i = 0; i < NUM_SPEC_VALUE && i < ARR_LEN; ++i) {
            input_data[i] = spec_value[i];
        }
        // Fill the rest of the array with random values from the defined ranges.
        if (ARR_LEN > NUM_SPEC_VALUE) {
            fill_random(input_data + NUM_SPEC_VALUE,
                        ARR_LEN - static_cast<uint32_t>(NUM_SPEC_VALUE));
        }
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests – mirrors the entries in test_data[] where expect_res = -1 */
/* -------------------------------------------------------------------------- */
TEST_F(ExpAFTest, InvalidInputs) {
    // Helper lambda to invoke the function and check the return code.
    auto call_and_check = [](const float *in, float *out, uint32_t len, int expected) {
        int rc = qhmath_exp_af(const_cast<float*>(in), out, len);
        EXPECT_EQ(rc, expected);
    };

    // 1) input valid, output nullptr
    call_and_check(input_data, nullptr, ARR_LEN, -1);

    // 2) input nullptr, output valid
    call_and_check(nullptr, output_data, ARR_LEN, -1);

    // 3) both nullptr
    call_and_check(nullptr, nullptr, ARR_LEN, -1);

    // 4) zero length (both pointers valid)
    call_and_check(input_data, output_data, 0, -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test – checks correctness against the scalar reference          */
/* -------------------------------------------------------------------------- */
TEST_F(ExpAFTest, ValidInput) {
    // Generate reference results.
    generate_ref(input_data, ref_data, ARR_LEN);

    // Execute the vectorised implementation.
    int rc = qhmath_exp_af(input_data, output_data, ARR_LEN);
    EXPECT_EQ(rc, 0);

    // Compare each element with a tolerance. The original tests used a
    // tolerance of 0.1f for similar functions; we keep a reasonably tight
    // tolerance here.
    const float tolerance = 1e-5f;
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        if (std::isnan(ref_data[i])) {
            EXPECT_TRUE(std::isnan(output_data[i]))
                << "Mismatch at index " << i << ": expected NaN";
        } else if (std::isinf(ref_data[i])) {
            EXPECT_EQ(std::signbit(ref_data[i]), std::signbit(output_data[i]))
                << "Sign mismatch for infinity at index " << i;
            EXPECT_TRUE(std::isinf(output_data[i]))
                << "Expected infinity at index " << i;
        } else {
            EXPECT_NEAR(output_data[i], ref_data[i], tolerance)
                << "Mismatch at index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Entry point for the test binary                                            */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    // Seed the RNG for reproducibility; the original code used rand().
    srand(0);
    return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
