#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_log2_af.cpp
 * @brief
 *   GoogleTest conversion for qhmath_hvx_log2_af accuracy & invalid-input tests.
 *
 * @details
 *   - Ranges: { (0,5], (5,10], (10,100], (100,1000] } — regenerated if the draw
 *     is <= 0.0f to avoid log2(0) or non-positive.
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

class Log2AfTest : public ::testing::Test {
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
      while (v <= 0.0f) { v = dist(rng); }
      input[i] = v;
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      ref[i] = std::log2f(input[i]);
    }
  }
};

TEST_F(Log2AfTest, InvalidInputs) {
  struct Case { float* in; float* out; uint32_t len; int expect; };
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
    int ret = qhmath_hvx_log2_af(c.in, c.out, c.len);
    EXPECT_EQ(ret, c.expect)
      << "Invalid case failed: in=" << static_cast<const void*>(c.in)
      << " out=" << static_cast<const void*>(c.out) << " len=" << c.len;
  }
}

TEST_F(Log2AfTest, AccuracyAcrossLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(output.begin(), output.end(), 0.0f);
    int ret = qhmath_hvx_log2_af(input.data(), output.data(), len);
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
 * GoogleTest Migration Notes for test_log2_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_log2_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid input/output arrays)
 *   - Typical flow (random ranges, special values)
 *   - Boundary checks (special floating‑point values)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> Manual initialization of first N elements
 *                                 with special values (0, -0, -inf, inf, NaN).
 *   - TEST_AF3_INIT_INPUT      -> fill_random() helper using ranges0.
 *   - TEST_GEN_REF_AF3(qhmath_log2_f) -> generate_ref() calling scalar qhmath_log2_f.
 *   - TEST_EXEC_PARAM_AF3 / TEST_EXEC_ACC_AF3 -> Direct calls to qhmath_log2_af
 *                                                with EXPECT_EQ / EXPECT_NEAR checks.
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include "qhmath.h"

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range0_t {
    float lo;
    float hi;
};

static const range0_t ranges0[] = {
    {0.0f,   0.707f},
    {0.707f, 10000.0f}
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

static const float spec_value[] = {
    0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN
};
static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);

/* -------------------------------------------------------------------------- */
/* Test fixture                                                               */
/* -------------------------------------------------------------------------- */

class Log2AFTest : public ::testing::Test {
protected:
    float input_data[ARR_LEN];
    float output_data[ARR_LEN];
    float ref_data[ARR_LEN];

    // Fill the array with random values taken from the defined ranges.
    void fill_random(float *arr, uint32_t len) {
        for (uint32_t i = 0; i < len; ++i) {
            const range0_t &r = ranges0[i % RANGE_CNT0];
            float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
            arr[i] = r.lo + rnd * (r.hi - r.lo);
        }
    }

    // Initialise the first NUM_SPEC_VALUE elements with the special values.
    void init_special_values(float *arr) {
        for (size_t i = 0; i < NUM_SPEC_VALUE && i < ARR_LEN; ++i) {
            arr[i] = spec_value[i];
        }
    }

    // Generate reference output using the scalar version qhmath_log2_f.
    void generate_ref(uint32_t len) {
        for (uint32_t i = 0; i < len; ++i) {
            ref_data[i] = qhmath_log2_f(input_data[i]);
        }
    }

    void SetUp() override {
        // deterministic seed for reproducibility
        srand(0);
        // initialise whole array with random values
        fill_random(input_data, ARR_LEN);
        // overwrite the first few entries with special values
        init_special_values(input_data);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests                                                         */
/* -------------------------------------------------------------------------- */

TEST_F(Log2AFTest, InvalidInputs) {
    // (input, output, length) combos that should return -1
    EXPECT_EQ(qhmath_log2_af(nullptr, output_data, ARR_LEN), -1);
    EXPECT_EQ(qhmath_log2_af(input_data, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhmath_log2_af(input_data, output_data, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (accuracy)                                                */
/* -------------------------------------------------------------------------- */

TEST_F(Log2AFTest, ValidInputAccuracy) {
    // generate reference using scalar implementation
    generate_ref(ARR_LEN);

    // call the vectorised function
    EXPECT_EQ(qhmath_log2_af(input_data, output_data, ARR_LEN), 0);

    // compare each element; tolerance chosen to match typical float accuracy
    const float tolerance = 1e-5f;
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        // NaN comparisons: both should be NaN
        if (std::isnan(ref_data[i])) {
            EXPECT_TRUE(std::isnan(output_data[i]))
			<< "index " << i << ": expected NaN";
        } else if (std::isinf(ref_data[i])) {
            EXPECT_TRUE(std::isinf(output_data[i]) &&
                        (std::signbit(ref_data[i]) == std::signbit(output_data[i])))
						<< "index " << i << ": expected " << ref_data[i];
        } else {
            EXPECT_NEAR(output_data[i], ref_data[i], tolerance)
			<< "index " << i;
        }
    }
}
/* -------------------------------------------------------------------------- */
/* Main entry point                                                            */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
