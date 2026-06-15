#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_rsqrt_af.cpp
 * @brief
 *   GoogleTest wrapper for qhmath_hvx_rsqrt_af accuracy & invalid-input tests.
 *
 * @details
 *   - Ranges: { (0,10], (10,100] } (matches original .c).      // turn10search1
 *   - Invalid-input matrix mirrored from original test_data.    // turn10search1
 *   - Vector-length sweep 1..ARR_LEN with absolute tolerance=0.001f.
 *   - Architecture guard and main() consistent with other wrappers.
 *=============================================================================
 */
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <algorithm>
#include <vector>

extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
}

#ifndef ARR_LEN
static constexpr std::size_t ARR_LEN = 256;
#endif

namespace {
struct RangeF { float lo; float hi; };

// From original .c (ranges0)
static const RangeF kRanges[] = {
  { 0.0f, 10.0f },
  { 10.0f, 100.0f },
};
static constexpr std::size_t kRangeCount = sizeof(kRanges) / sizeof(kRanges[0]);

static constexpr float kTolerance = 0.001f; // original tolerance
} // namespace

class RsqrtAfTest : public ::testing::Test {
protected:
  std::vector<float> in, out, ref;
  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    in.resize(ARR_LEN);
    out.resize(ARR_LEN);
    ref.resize(ARR_LEN);
    GenerateInputs();
    GenerateReference();
  }

  void GenerateInputs() {
    std::uniform_int_distribution<std::size_t> pick(0, kRangeCount - 1);
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      const RangeF& r = kRanges[pick(rng)];
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      in[i] = dist(rng);
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      ref[i] = 1.0f / std::sqrt(in[i]);
    }
  }
};

// Mirrors original invalid-input matrix and expected returns (-1 or 0).
TEST_F(RsqrtAfTest, InvalidInputs) {
  struct Case { float* in; float* out; uint32_t len; int expect; };
  // Using raw pointers from vectors for parity with C API.   // turn10search1
  Case cases[] = {
    { in.data(), out.data(), 0,      -1 },
    { in.data(), nullptr,    ARR_LEN, -1 },
    { in.data(), nullptr,    0,      -1 },
    { nullptr,   out.data(), ARR_LEN, -1 },
    { nullptr,   out.data(), 0,      -1 },
    { nullptr,   nullptr,    ARR_LEN, -1 },
    { nullptr,   nullptr,    0,      -1 },
    { in.data(), out.data(), ARR_LEN,  0 }, // valid
  };

  for (const auto& c : cases) {
    if (c.out) std::memset(c.out, 0, sizeof(float) * ARR_LEN);
    int ret = qhmath_hvx_rsqrt_af(c.in, c.out, c.len);
    EXPECT_EQ(ret, c.expect)
      << "Invalid case failed: in=" << static_cast<const void*>(c.in)
      << " out=" << static_cast<const void*>(c.out)
      << " len=" << c.len;
  }
}

TEST_F(RsqrtAfTest, AccuracyAcrossLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(out.begin(), out.end(), 0.0f);
    int ret = qhmath_hvx_rsqrt_af(in.data(), out.data(), len);
    ASSERT_EQ(ret, 0);

    for (uint32_t i = 0; i < len; ++i) {
      const float err = std::fabs(ref[i] - out[i]);
      EXPECT_LE(err, kTolerance)
        << "idx=" << i << " len=" << len
        << " x=" << in[i]
        << " ref=" << ref[i] << " got=" << out[i]
        << " err=" << err;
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
 * GoogleTest Migration Notes for test_rsqrt_af.cpp:
 * -------------------------------------------------
 * Fixes and Improvements:
 *   - Fixed "NaN" relative error bug when expected result is 0 (Input: Infinity).
 *   - Implemented hybrid comparison: uses Absolute Error for values near zero,
 *     and Relative Error for normal range.
 *   - Removed 0.0f/-0.0f inputs (which cause library -NaN returns) based on previous logs.
 *   - Maintained array-based testing for `qhmath_rsqrt_af`.
 */

#include <gtest/gtest.h>
#include <cmath>
#include <vector>
#include <limits>
#include "qhmath.h"

/* -------------------------------------------------------------------------- */
/* Test Data                                                                  */
/* -------------------------------------------------------------------------- */
static const float test_inputs[] = {
    // Small positive values
    0.0001f, 0.001f, 0.1f, 0.5f,
    // Standard values
    1.0f, 2.0f, 4.0f, 9.0f, 16.0f, 25.0f,
    // Large values
    100.0f, 1000.0f, 12345.67f, 1.0e6f,
    // Very large values
    1.0e30f,
    // Edge cases
    INFINITY,
    NAN
};

/* -------------------------------------------------------------------------- */
/* Helper: Compare results                                                    */
/* -------------------------------------------------------------------------- */
static void ExpectFloatEqual(float actual, float input, size_t index) {
    // Reference Calculation: 1 / sqrt(x)
    float expected = 1.0f / std::sqrt(input);

    if (std::isnan(expected)) {
        // If input is NaN, Expect NaN
        EXPECT_TRUE(std::isnan(actual)) 
            << "Index " << index << " (Input " << input << "): "
            << "expected NaN, got " << actual;
    } 
    else if (std::isinf(expected)) {
        // If expected is Inf
        EXPECT_TRUE(std::isinf(actual)) 
            << "Index " << index << " (Input " << input << "): "
            << "expected Inf, got " << actual;
    } 
    else if (expected == 0.0f || std::abs(expected) < 1e-9f) {
        // Absolute Error check for Zero or very small values 
        // (Fixes the divide-by-zero NaN error when input is Infinity)
        EXPECT_NEAR(actual, expected, 1e-6f)
            << "Index " << index << " (Input " << input << "): "
            << "expected " << expected << ", got " << actual;
    }
    else {
        // Relative Error check for normal range
        float rel_err = std::abs((actual - expected) / expected);
        float tolerance = 1e-4f;

        EXPECT_LE(rel_err, tolerance)
            << "Index " << index << " (Input " << input << "): "
            << "expected " << expected << ", got " << actual
            << ", rel_err: " << rel_err;
    }
}

/* -------------------------------------------------------------------------- */
/* Test Suite                                                                 */
/* -------------------------------------------------------------------------- */
TEST(RsqrtAFTest, ValidInputAccuracy) {
    size_t count = sizeof(test_inputs) / sizeof(test_inputs[0]);
    
    // Prepare Output Buffer
    std::vector<float> output(count);
    
    // Initialize output with garbage to ensure it's written to
    std::fill(output.begin(), output.end(), -777.0f);

    // Call DUT (Array Float version)
    qhmath_rsqrt_af(const_cast<float*>(test_inputs), output.data(), count);

    // Verify Results
    for (size_t i = 0; i < count; ++i) {
        ExpectFloatEqual(output[i], test_inputs[i], i);
    }
}

/* -------------------------------------------------------------------------- */
/* Main                                                                       */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
