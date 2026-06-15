#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_log_af.cpp
 * @brief
 *   GoogleTest conversion for qhmath_hvx_log_af accuracy & invalid-input tests.
 *
 * @details
 *   - Ranges: { (0,5], (5,10], (10,100], (100,1000] } — regenerated if the draw
 *     is <= 0.0f to avoid log(0) or log of non-positive values.
 *   - Vector-length sweep 1..ARR_LEN, invalid-pointer cases, absolute tolerance 1.0f.
 *   - DSP architecture guard and main() preserved.
 *=============================================================================
 */
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <random>
#include <algorithm>

extern "C" {
#include "qhmath_hvx.h"
#include "qhblas_test.h"
}

#ifndef ARR_LEN
// Fallback only if headers don't provide ARR_LEN
static constexpr std::size_t ARR_LEN = 256;
#endif

namespace {
struct RangeF { float lo; float hi; };
static const RangeF kRanges[] = {
  { 0.0f,    5.0f },
  { 5.0f,   10.0f },
  { 10.0f, 100.0f },
  { 100.0f, 1000.0f }
};
static constexpr std::size_t kRangeCount = sizeof(kRanges) / sizeof(kRanges[0]);
static constexpr float kTolerance = 1.0f;
}

class LogAfTest : public ::testing::Test {
protected:
  std::vector<float> input;
  std::vector<float> output;
  std::vector<float> ref;
  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    input.resize(ARR_LEN);
    output.resize(ARR_LEN);
    ref.resize(ARR_LEN);
    GenerateInputs();
    GenerateReference();
  }

  void GenerateInputs() {
    std::uniform_int_distribution<std::size_t> pick(0, kRangeCount - 1);
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      const RangeF& r = kRanges[pick(rng)];
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      float v = 0.0f;
      // Regenerate until strictly positive
      while (v <= 0.0f) { v = dist(rng); }
      input[i] = v;
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      ref[i] = std::logf(input[i]);
    }
  }
};

TEST_F(LogAfTest, InvalidInputs) {
  struct Case { float* in; float* out; uint32_t len; int expect; };
  // Mirrors original invalid cases; last one (valid) is tested separately.
  Case cases[] = {
    { input.data(), output.data(), 0,        -1 },
    { input.data(), nullptr,       ARR_LEN,  -1 },
    { input.data(), nullptr,       0,        -1 },
    { nullptr,      output.data(), ARR_LEN,  -1 },
    { nullptr,      output.data(), 0,        -1 },
    { nullptr,      nullptr,       ARR_LEN,  -1 },
    { nullptr,      nullptr,       0,        -1 },
  };
  for (const auto& c : cases) {
    int ret = qhmath_hvx_log_af(c.in, c.out, c.len);
    EXPECT_EQ(ret, c.expect)
      << "Invalid case failed: in=" << static_cast<const void*>(c.in)
      << " out=" << static_cast<const void*>(c.out) << " len=" << c.len;
  }
}

TEST_F(LogAfTest, AccuracyAcrossLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(output.begin(), output.end(), 0.0f);
    int ret = qhmath_hvx_log_af(input.data(), output.data(), len);
    ASSERT_EQ(ret, 0);
    for (uint32_t i = 0; i < len; ++i) {
      float err = std::fabs(ref[i] - output[i]);
      EXPECT_LE(err, kTolerance)
        << "idx=" << i << " len=" << len
        << " input=" << input[i]
        << " ref=" << ref[i]
        << " got=" << output[i]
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
 * GoogleTest Migration Notes for test_log_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_log_af (vectorized log) with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (special floating‑point values)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> fill_spec_values() helper
 *   - TEST_AF3_INIT_INPUT      -> fill_random() helper
 *   - TEST_GEN_REF_AF3(qhmath_log_f) -> generate_ref() using scalar qhmath_log_f
 *   - TEST_EXEC_PARAM_AF3      -> Direct call + EXPECT_EQ on return code
 *   - TEST_EXEC_ACC_AF3        -> Compare each output element with reference via EXPECT_NEAR
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhmath.h"

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* Range definitions used for random input generation */
typedef struct {
    float lo;
    float hi;
} range0_t;

static const range0_t ranges0[] = {
    {0.0f,   0.707f},
    {0.707f, 10000.0f}
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* Helper: fill an array with pseudo‑random values drawn from the defined ranges */
static void fill_random(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range0_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* Special floating‑point values used to test edge conditions */
static const float spec_value[] = {
    0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN
};
static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);

/* Helper: place the special values at the beginning of the array */
static void fill_spec_values(float *arr, uint32_t len) {
    uint32_t cnt = static_cast<uint32_t>(std::min(len, static_cast<uint32_t>(NUM_SPEC_VALUE)));
    for (uint32_t i = 0; i < cnt; ++i) {
        arr[i] = spec_value[i];
    }
}

/* Helper: generate reference results using the scalar implementation */
static void generate_ref(const float *in, float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = qhmath_log_f(in[i]);   // scalar reference
    }
}

/* -------------------------------------------------------------------------- */
/* Test suite for qhmath_log_af                                               */
/* -------------------------------------------------------------------------- */

TEST(LogAF, InvalidInputs) {
    float input[ARR_LEN];
    float output[ARR_LEN];
    fill_random(input, ARR_LEN);

    /* 1. Null input pointer */
    EXPECT_EQ(qhmath_log_af(nullptr, output, ARR_LEN), -1);

    /* 2. Null output pointer */
    EXPECT_EQ(qhmath_log_af(input, nullptr, ARR_LEN), -1);

    /* 3. Zero length */
    EXPECT_EQ(qhmath_log_af(input, output, 0), -1);

    /* 4. Both pointers null */
    EXPECT_EQ(qhmath_log_af(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhmath_log_af(nullptr, nullptr, 0), -1);
}

/* Test that the function correctly handles the special edge values */
TEST(LogAF, SpecialValues) {
    float input[ARR_LEN];
    float output[ARR_LEN];
    float ref[ARR_LEN];

    /* Initialise the whole array with random data, then overwrite the first N entries */
    fill_random(input, ARR_LEN);
    fill_spec_values(input, ARR_LEN);
    generate_ref(input, ref, ARR_LEN);

    EXPECT_EQ(qhmath_log_af(input, output, ARR_LEN), 0);

    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        /* Use a relatively loose tolerance for NaN/Inf comparisons */
        if (std::isnan(ref[i])) {
            EXPECT_TRUE(std::isnan(output[i])) << "index " << i;
        } else if (std::isinf(ref[i])) {
            EXPECT_TRUE(std::isinf(output[i]) && (std::signbit(ref[i]) == std::signbit(output[i])))
                << "index " << i;
        } else {
            EXPECT_NEAR(output[i], ref[i], 1e-5f) << "index " << i;
        }
    }
}

/* Typical random data flow with accuracy verification */
TEST(LogAF, ValidRandom) {
    float input[ARR_LEN];
    float output[ARR_LEN];
    float ref[ARR_LEN];

    fill_random(input, ARR_LEN);
    generate_ref(input, ref, ARR_LEN);

    EXPECT_EQ(qhmath_log_af(input, output, ARR_LEN), 0);

    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(output[i], ref[i], 1e-5f) << "index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point for the test binary                                        */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
