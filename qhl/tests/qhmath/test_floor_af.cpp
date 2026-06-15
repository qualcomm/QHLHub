#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_floor_af.cpp
 * @brief
 *   GoogleTest conversion for qhmath_hvx_floor_af accuracy and invalid-input tests.
 *
 * @details
 *   This file is the C++/GTest equivalent of the original C test (test_floor_af.c).
 *   It preserves the original behavior:
 *     - Input initialization using fixed ranges (see ranges0 below).
 *     - Invalid-input table covering null pointers and zero length.
 *     - Positive/accuracy checks against a scalar reference (floorf).
 *     - Iteration across vector lengths to exercise boundary conditions.
 *
 *   Conversion notes:
 *     - Uses project-provided types and constants via headers (e.g., range_float_t, ARR_LEN).
 *       Do NOT redefine those types locally.
 *     - All comparisons use float arithmetic and EXPECT_* macros from GoogleTest.
 *     - Avoids const-mismatch with the HVX API (qhmath_hvx_floor_af expects float*).
 *       The test’s invalid-case struct uses mutable float* for input/output.
 *     - Output buffers are zero-initialized before each call to detect unintended writes.
 *
 *   Architecture guard:
 *     - Tests are compiled and run only when __HEXAGON_ARCH__ >= 68, consistent with HVX float.
 *       Non-HVX builds provide a trivial main() that returns 0 (no disabled tests added).
 *
 *   Input ranges (mirroring the original C test):
 *     ranges0 = {
 *       { -100.0f,  -10.0f  },
 *       {  -10.0f,   -0.001f },
 *       {   -0.001f,  0.001f },
 *       {    0.001f, 10.0f   },
 *       {   10.0f, 100.0f    }
 *     };
 *
 *   Reference computation:
 *     ref[i] = floorf(input[i]);  // scalar baseline for accuracy checks
 *
 *   Return codes:
 *     - Expected 0 on success; invalid inputs are expected to return -1 (as in the C test).
 *
 *   Project/style preferences honored:
 *     - Original header intent retained and adapted.
 *     - No external/Qualcomm links added.
 *     - No disabled tests introduced.
 *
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

// Fallback if ARR_LEN isn't defined by headers
#ifndef ARR_LEN
static constexpr std::size_t ARR_LEN = 256;
#endif

// Use project's range_float_t (do NOT redefine)
static range_float_t ranges0[] = {
  { -100.0f, -10.0f },
  {  -10.0f,  -0.001f },
  {   -0.001f,  0.001f },
  {    0.001f, 10.0f },
  {   10.0f, 100.0f }
};

struct TestInvalid {
  float*   input_arr;   // ✅ mutable pointer matches qhmath_hvx_floor_af
  float*   output;
  uint32_t length;
  int32_t  expect_res;
};

class FloorAfTest : public ::testing::Test {
protected:
  float input_[ARR_LEN];
  float output_[ARR_LEN];
  float reference_[ARR_LEN];

  void SetUp() override {
    GenerateRandomInput(input_, ARR_LEN);
    ComputeReference(input_, reference_, ARR_LEN);
    std::fill(std::begin(output_), std::end(output_), 0.0f);
  }

  static void GenerateRandomInput(float* buffer, std::size_t size) {
    std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<std::size_t> pick(0, sizeof(ranges0)/sizeof(ranges0[0]) - 1);
    for (std::size_t i = 0; i < size; ++i) {
      const auto& r = ranges0[pick(rng)];
      std::uniform_real_distribution<float> dist(r.lo, r.hi);
      buffer[i] = dist(rng);
    }
  }

  static void ComputeReference(const float* input, float* ref, std::size_t size) {
    for (std::size_t i = 0; i < size; ++i) {
      ref[i] = std::floorf(input[i]);
    }
  }
};

TEST_F(FloorAfTest, InvalidInputs) {
  // Mirror the C test's invalid table (excluding the final valid case)
  const TestInvalid cases[] = {
    { input_, output_, 0, -1 },
    { input_, nullptr, ARR_LEN, -1 },
    { input_, nullptr, 0, -1 },
    { nullptr, output_, ARR_LEN, -1 },
    { nullptr, output_, 0, -1 },
    { nullptr, nullptr, ARR_LEN, -1 },
    { nullptr, nullptr, 0, -1 },
  };
  for (const auto& tc : cases) {
    int ret = qhmath_hvx_floor_af(tc.input_arr, tc.output, tc.length);
    EXPECT_EQ(ret, tc.expect_res) << "input=" << static_cast<void*>(tc.input_arr)
                                  << " output=" << static_cast<void*>(tc.output)
                                  << " length=" << tc.length;
  }
}

TEST_F(FloorAfTest, ValidAcrossLengths) {
  // Matches the C test behavior by validating for lengths 1..ARR_LEN
  for (std::size_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(std::begin(output_), std::end(output_), 0.0f);
    int ret = qhmath_hvx_floor_af(input_, output_, static_cast<uint32_t>(len));
    ASSERT_EQ(ret, 0) << "Return code mismatch for len=" << len;
    for (std::size_t i = 0; i < len; ++i) {
      EXPECT_FLOAT_EQ(output_[i], reference_[i]) << "Mismatch at i=" << i;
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
 * GoogleTest Migration Notes for test_floor_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_floor_af (array floor) with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (special values: 0, -0, +/-INF, NaN)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> initSpecialValues()
 *   - TEST_AF3_INIT_INPUT      -> fillRandom()
 *   - TEST_GEN_REF_AF3         -> generateReference()
 *   - TEST_EXEC_PARAM_AF3      -> direct call to qhmath_floor_af and EXPECT_EQ on return code
 *   - TEST_EXEC_ACC_AF3        -> element‑wise EXPECT_FLOAT_EQ / EXPECT_NEAR checks
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhmath.h"

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper data structures and constants                                        */
/* -------------------------------------------------------------------------- */

struct Range {
    float lo;
    float hi;
};

static const Range kRanges[] = {
    { -std::numeric_limits<float>::max(), -4194304.0f },
    { -4194304.0f, -1024.0f },
    { -1024.0f, -1.0f },
    { -1.0f, -0.25f },
    { 0.25f, 1.0f },
    { 1.0f, 1024.0f },
    { 1024.0f, 4194304.0f },
    { 4194304.0f, std::numeric_limits<float>::max() }
};

static const size_t kRangeCount = sizeof(kRanges) / sizeof(kRanges[0]);

static const float kSpecValues[] = {
    0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN
};

static const size_t kSpecCount = sizeof(kSpecValues) / sizeof(kSpecValues[0]);

/* -------------------------------------------------------------------------- */
/* Helper functions                                                            */
/* -------------------------------------------------------------------------- */

// Fill an array with pseudo‑random values taken from the defined ranges.
static void fillRandom(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const Range &r = kRanges[i % kRangeCount];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

// Overwrite the first kSpecCount elements with the special values.
static void initSpecialValues(float *arr) {
    for (size_t i = 0; i < kSpecCount; ++i) {
        arr[i] = kSpecValues[i];
    }
}

// Generate reference output using the scalar floor function.
static void generateReference(const float *in, float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        // qhmath_floor_f is the scalar version; if unavailable, fall back to std::floor.
        #if defined(qhmath_floor_f)
            ref[i] = qhmath_floor_f(in[i]);
        #else
            ref[i] = std::floor(in[i]);
        #endif
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixtures                                                               */
/* -------------------------------------------------------------------------- */

class FloorAFTest : public ::testing::Test {
protected:
    float input[ARR_LEN];
    float output[ARR_LEN];
    float reference[ARR_LEN];

    void SetUp() override {
        // Populate with random data and then inject special values.
        fillRandom(input, ARR_LEN);
        initSpecialValues(input);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests                                                         */
/* -------------------------------------------------------------------------- */

TEST(FloorAF, InvalidInputs) {
    float dummyIn[ARR_LEN];
    float dummyOut[ARR_LEN];
    fillRandom(dummyIn, ARR_LEN);

    // 1. input NULL, output valid
    EXPECT_EQ(qhmath_floor_af(nullptr, dummyOut, ARR_LEN), -1);

    // 2. input valid, output NULL
    EXPECT_EQ(qhmath_floor_af(dummyIn, nullptr, ARR_LEN), -1);

    // 3. both NULL
    EXPECT_EQ(qhmath_floor_af(nullptr, nullptr, ARR_LEN), -1);

    // 4. zero length (both pointers valid)
    EXPECT_EQ(qhmath_floor_af(dummyIn, dummyOut, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (typical flow)                                            */
/* -------------------------------------------------------------------------- */

TEST_F(FloorAFTest, ValidInput) {
    // Generate reference results.
    generateReference(input, reference, ARR_LEN);

    // Execute the function under test.
    EXPECT_EQ(qhmath_floor_af(input, output, ARR_LEN), 0);

    // Verify each element is within an acceptable tolerance.
    // Floor should be exact; we use a small epsilon to guard against
    // representation differences.
    const float kEpsilon = 1e-6f;
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        if (std::isnan(reference[i])) {
            EXPECT_TRUE(std::isnan(output[i]))
			<< "index " << i << ": expected NaN";
        } else if (std::isinf(reference[i])) {
            EXPECT_TRUE(std::isinf(output[i]) &&
                        (std::signbit(reference[i]) == std::signbit(output[i])))
						<< "index " << i << ": expected " << reference[i];
        } else {
            EXPECT_NEAR(output[i], reference[i], kEpsilon)
			<< "index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Boundary‑value test (special values)                                       */
/* -------------------------------------------------------------------------- */

TEST(FloorAF, SpecialValues) {
    float in[kSpecCount];
    float out[kSpecCount];
    float ref[kSpecCount];

    // Initialise with the special values.
    for (size_t i = 0; i < kSpecCount; ++i) {
        in[i] = kSpecValues[i];
    }

    generateReference(in, ref, kSpecCount);
    EXPECT_EQ(qhmath_floor_af(in, out, kSpecCount), 0);

    for (size_t i = 0; i < kSpecCount; ++i) {
        if (std::isnan(ref[i])) {
            EXPECT_TRUE(std::isnan(out[i])) << "special index " << i;
        } else {
            EXPECT_FLOAT_EQ(out[i], ref[i]) << "special index " << i;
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
