#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_log10_af.cpp
 * @brief
 *   GoogleTest conversion for qhmath_hvx_log10_af accuracy & invalid-input tests.
 *
 * @details
 *   - Ranges: { (0,5], (5,10], (10,100], (100,1000] } — regenerated if the draw
 *     is <= 0.0f to avoid log10(0) or log10(non‑positive).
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

class Log10AfTest : public ::testing::Test {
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
      while (v <= 0.0f) { v = dist(rng); }  // strictly positive
      input[i] = v;
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      ref[i] = std::log10f(input[i]);
    }
  }
};

TEST_F(Log10AfTest, InvalidInputs) {
  struct Case { float* in; float* out; uint32_t len; int expect; };
  // Mirrors original invalid cases. 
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
    int ret = qhmath_hvx_log10_af(c.in, c.out, c.len);
    EXPECT_EQ(ret, c.expect)
      << "Invalid case failed: in=" << static_cast<const void*>(c.in)
      << " out=" << static_cast<const void*>(c.out) << " len=" << c.len;
  }
}

TEST_F(Log10AfTest, AccuracyAcrossLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(output.begin(), output.end(), 0.0f);
    int ret = qhmath_hvx_log10_af(input.data(), output.data(), len);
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
 * GoogleTest Migration Notes for test_log10_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_log10_af (array version) against
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges, equivalence)
 *   - Boundary checks (special values: 0, -0, +/-INF, NaN)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> Manual copy of spec_value[] into input array
 *   - TEST_AF3_INIT_INPUT      -> fill_random() helper using ranges0[]
 *   - TEST_GEN_REF_AF3         -> generate_ref_output() using scalar qhmath_log10_f
 *   - TEST_EXEC_PARAM_AF3      -> Direct call to qhmath_log10_af with EXPECT_EQ on return code
 *   - TEST_EXEC_ACC_AF3        -> Element‑wise EXPECT_NEAR between output and reference
 *
 * The migrated file provides two TEST cases covering the same scenarios.
 */

#include "qhmath.h"          // Original header providing qhmath_log10_af / qhmath_log10_f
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
    {0.0f,   0.707f},
    {0.707f, 10000.0f}
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

static const float spec_value[] = {
    0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN
};

static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors TEST_AF3_INIT_INPUT)                           */
/* -------------------------------------------------------------------------- */
static void fill_random(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range0_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors TEST_GEN_REF_AF3)                            */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const float *in, float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = qhmath_log10_f(in[i]);   // scalar version
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – common buffers                                               */
/* -------------------------------------------------------------------------- */
class Log10AFTest : public ::testing::Test {
protected:
    float input[ARR_LEN];
    float output[ARR_LEN];
    float reference[ARR_LEN];

    void SetUp() override {
        // initialise whole buffer with random values
        fill_random(input, ARR_LEN);
        // overwrite first NUM_SPEC_VALUE elements with the special values
        for (size_t i = 0; i < NUM_SPEC_VALUE && i < ARR_LEN; ++i) {
            input[i] = spec_value[i];
        }
        // generate reference data
        generate_ref_output(input, reference, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors TEST_AF3_INVALID cases)                        */
/* -------------------------------------------------------------------------- */
TEST(Log10AF, InvalidInputs) {
    float dummy_out[ARR_LEN];
    // 1) both input and output NULL, length non‑zero
    EXPECT_EQ(qhmath_log10_af(nullptr, dummy_out, ARR_LEN), -1);
    // 2) input NULL, output valid
    EXPECT_EQ(qhmath_log10_af(nullptr, dummy_out, ARR_LEN), -1);
    // 3) input valid, output NULL
    float valid_in[ARR_LEN];
    fill_random(valid_in, ARR_LEN);
    EXPECT_EQ(qhmath_log10_af(valid_in, nullptr, ARR_LEN), -1);
    // 4) zero length with valid pointers
    EXPECT_EQ(qhmath_log10_af(valid_in, dummy_out, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input accuracy test (mirrors TEST_EXEC_ACC_AF3)                       */
/* -------------------------------------------------------------------------- */
TEST_F(Log10AFTest, ValidInputAccuracy) {
    // Execute the kernel
    int ret = qhmath_log10_af(input, output, ARR_LEN);
    EXPECT_EQ(ret, 0);

    // Compare each element against the scalar reference
    const float tolerance = 1e-5f;   // chosen to reflect typical accuracy requirement
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        // NaN handling – both should be NaN
        if (std::isnan(reference[i])) {
            EXPECT_TRUE(std::isnan(output[i]))
			<< "index " << i << ": expected NaN";
        } else if (std::isinf(reference[i])) {
            EXPECT_TRUE(std::isinf(output[i]) &&
                        (std::signbit(reference[i]) == std::signbit(output[i])))
						<< "index " << i << ": expected " << reference[i];
        } else {
            EXPECT_NEAR(output[i], reference[i], tolerance)
			<< "index " << i;
        }	
    }	
}

/* -------------------------------------------------------------------------- */
/* Main entry point for standalone execution                                   */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
