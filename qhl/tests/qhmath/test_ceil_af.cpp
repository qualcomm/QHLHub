#if RUN_ON_HVX == 1


/**
 * GoogleTest Migration Notes for test_clipping_af.c:
 * - Original logic tested qhmath_hvx_clipping_af with invalid inputs, typical ranges,
 *   and correctness against a scalar reference.
 * - We generate inputs from several intervals and verify outputs.
 */
#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68)

#include <gtest/gtest.h>
#include <cmath>
#include <cstdint>
#include <random>
#include <algorithm>

#include "qhmath_hvx.h"
#include "qhblas_test.h"  // Provides ARR_LEN and range_float_t (fields: lo, hi)

// Invalid-case descriptor
struct TestInvalid {
  const float *input_arr;
  float *output;
  uint32_t length;
  int32_t expect_res;
};

// Ranges used to fill the input array (match legacy intent)
static const range_float_t ranges0[] = {
  { -100.0f, -10.0f },
  { -10.0f,  -0.001f },
  { -0.001f,  0.001f },
  {  0.001f,  10.0f  },
  { 10.0f,    100.0f }
};
static constexpr size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(*ranges0);

class ClippingAFTest : public ::testing::Test {
protected:
  // Buffers – size matches ARR_LEN
  float input_arr[ARR_LEN];
  float output[ARR_LEN];
  float ref_output[ARR_LEN];

  // Random generator
  std::mt19937 rng{std::random_device{}()};

  // Fill input_arr with random values across defined ranges
  void generateInput() {
    std::uniform_int_distribution<size_t> range_dist(0, RANGE_CNT0 - 1);
    for (size_t i = 0; i < ARR_LEN; ++i) {
      const auto &r = ranges0[range_dist(rng)];
      // range_float_t uses fields 'lo' and 'hi'
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      input_arr[i] = dist(rng);
    }
  }

  // Compute scalar reference: clip to [clip_lo, clip_hi] (example bounds)
  void generateReference(float clip_lo, float clip_hi) {
    for (size_t i = 0; i < ARR_LEN; ++i) {
      float x = input_arr[i];
      ref_output[i] = std::min(std::max(x, clip_lo), clip_hi);
    }
  }

  // Helper to run the function under test (adjust signature as needed)
  int runClippingAF(const float *in, float *out, uint32_t len,
                    float clip_lo, float clip_hi) {
    // If qhmath_hvx_clipping_af expects non-const input (float*), cast away const
    return qhmath_hvx_clipping_af(const_cast<float *>(in), out, len, clip_lo, clip_hi);
  }

  // Invalid test cases (example set; adapt to your API’s expected error returns)
  const TestInvalid invalid_cases[5] = {
    { input_arr, output, 0,        -1 },
    { input_arr, nullptr, ARR_LEN, -1 },
    { nullptr,   output,  ARR_LEN, -1 },
    { nullptr,   nullptr, ARR_LEN, -1 },
    { nullptr,   nullptr, 0,       -1 }
  };
};

// Invalid input tests
TEST_F(ClippingAFTest, InvalidInputs) {
  // Choose clipping bounds; match what the original test expects
  const float clip_lo = -50.0f;
  const float clip_hi =  50.0f;

  for (const auto &tc : invalid_cases) {
    int ret = runClippingAF(tc.input_arr, tc.output, tc.length, clip_lo, clip_hi);
    EXPECT_EQ(ret, tc.expect_res) << "Failed for case with "
                                  << "input="  << static_cast<const void*>(tc.input_arr)
                                  << ", output=" << static_cast<void*>(tc.output)
                                  << ", length=" << tc.length;
  }
}

// Positive case – clipping produces expected results
TEST_F(ClippingAFTest, ValidClippingAgainstReference) {
  // Define clipping bounds to test (match legacy)
  const float clip_lo = -50.0f;
  const float clip_hi =  50.0f;

  // Prepare data and reference
  generateInput();
  generateReference(clip_lo, clip_hi);

  // Run HVX implementation
  int ret = runClippingAF(input_arr, output, ARR_LEN, clip_lo, clip_hi);
  EXPECT_EQ(ret, 0) << "Function should succeed for valid inputs";

  // Verify element-wise against scalar reference
  for (size_t i = 0; i < ARR_LEN; ++i) {
    EXPECT_FLOAT_EQ(output[i], ref_output[i])
        << "Mismatch at index " << i
        << " (input=" << input_arr[i]
        << ", lo=" << clip_lo << ", hi=" << clip_hi << ")";
  }
}

// Explicit main so CDSP harness can invoke this test binary
int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#else
int main() { return 0; }
#endif

#else

/**
 * GoogleTest Migration Notes for test_ceil_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_ceil_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges/equivalence)
 *   - Boundary checks (special values: 0, -0, +/-INF, NaN)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> initSpecValues()
 *   - TEST_AF3_INIT_INPUT      -> fillRandomRanges()
 *   - TEST_GEN_REF_AF3(qhmath_ceil_f) -> generateReference()
 *   - TEST_EXEC_PARAM_AF3      -> direct call to qhmath_ceil_af with EXPECT_EQ
 *   - TEST_EXEC_ACC_AF3        -> element‑wise EXPECT_FLOAT_EQ comparison
 *
 * The test data array is iterated explicitly instead of using the macro.
 */

#include "qhmath.h"          // provides qhmath_ceil_af, qhmath_ceil_f, float_a8_t
#include "gtest/gtest.h"
#include <cstdlib>
#include <cstdint>
#include <cmath>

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
    { -std::numeric_limits<float>::max(), -4194304.0f },
    { -4194304.0f, -1024.0f },
    { -1024.0f, -1.0f },
    { -1.0f, -0.25f },
    { 0.25f, 1.0f },
    { 1.0f, 1024.0f },
    { 1024.0f, 4194304.0f },
    { 4194304.0f, std::numeric_limits<float>::max() }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

static const float spec_value[] = { 0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN };
static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);

/* -------------------------------------------------------------------------- */
/* Helper functions                                                            */
/* -------------------------------------------------------------------------- */

// Fill the first `cnt` elements of `arr` with the special values defined above.
// Each `float_a8_t` holds 8 floats; we broadcast the same special value to all lanes.
static void initSpecValues(float_a8_t *arr, size_t cnt) {
    for (size_t i = 0; i < cnt; ++i) {
        float val = spec_value[i % NUM_SPEC_VALUE];
		arr[i] = val;
    }
}

// Fill `arr` (starting at index `start`) with random values drawn from the
// ranges defined in `ranges0`. The selection cycles through the range list.
static void fillRandomRanges(float_a8_t *arr, size_t start, size_t cnt) {

   for (size_t i = 0; i < cnt; ++i) {
     const range0_t &r = ranges0[(start + i) % RANGE_CNT0];
     float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
     arr[start + i] = r.lo + rnd * (r.hi - r.lo);
   }
}

// Generate reference output by applying the scalar ceil function to each lane.
static void generateReference(const float_a8_t *in, float_a8_t *ref, size_t len) {
    for (size_t i = 0; i < len; ++i) {
		ref[i] = qhmath_ceil_f(in[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixtures                                                               */
/* -------------------------------------------------------------------------- */

class CeilAFTest : public ::testing::Test {
protected:
    float_a8_t input_data[ARR_LEN];
    float_a8_t output_data[ARR_LEN];
    float_a8_t ref_data[ARR_LEN];

    void SetUp() override {
        // Ensure deterministic randomness for reproducibility
        srand(0);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests                                                         */
/* -------------------------------------------------------------------------- */

TEST_F(CeilAFTest, InvalidInputs) {
    // Prepare a valid buffer for the cases that need it
    fillRandomRanges(input_data, 0, ARR_LEN);
    fillRandomRanges(output_data, 0, ARR_LEN);

    // Each entry mirrors the original `test_data` array that expects -1.
    EXPECT_EQ(qhmath_ceil_af(nullptr, output_data, ARR_LEN), -1);
    EXPECT_EQ(qhmath_ceil_af(input_data, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhmath_ceil_af(input_data, output_data, 0), -1);
    EXPECT_EQ(qhmath_ceil_af(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhmath_ceil_af(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input (accuracy) test                                                 */
/* -------------------------------------------------------------------------- */

TEST_F(CeilAFTest, ValidInputAccuracy) {
    // 1) Initialise first NUM_SPEC_VALUE elements with special values
    initSpecValues(input_data, NUM_SPEC_VALUE);

    // 2) Fill the remainder with random values from the defined ranges
    if (ARR_LEN > NUM_SPEC_VALUE) {
        fillRandomRanges(input_data, NUM_SPEC_VALUE,
                         ARR_LEN - NUM_SPEC_VALUE);
    }

    // 3) Generate reference results using the scalar version
    generateReference(input_data, ref_data, ARR_LEN);

    // 4) Execute the vectorised function
    EXPECT_EQ(qhmath_ceil_af(input_data, output_data, ARR_LEN), 0);

    // 5) Verify each lane against the reference with exact float equality
    for (size_t i = 0; i < ARR_LEN; ++i) {
		// NaN comparisons: EXPECT_TRUE(isnan(...)) because NaN != NaN
		float out = output_data[i];
		float ref = ref_data[i];
		if (std::isnan(ref)) {
		  EXPECT_TRUE(std::isnan(out))
			<< "Mismatch at element " << i << ": expected NaN, got " << out;
		} else {
		  EXPECT_FLOAT_EQ(out, ref)
			<< "Mismatch at element " << i;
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
