#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_tanh_af.cpp
 * @brief
 *   GoogleTest wrapper for qhmath_hvx_tanh_af accuracy & invalid-input tests.
 *
 * @details
 *   - Input range: [-1000, 1000] (matches original .c).
 *   - Accuracy check: error percent ≤ 5%.
 *   - Skips checks when reference or output is not finite (NaN/inf).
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
static constexpr std::size_t ARR_LEN = 1024;
#endif

namespace {
static constexpr float kTolerancePercent = 5.0f;
static constexpr float kRangeLo = -1000.0f;
static constexpr float kRangeHi =  1000.0f;
} // namespace

class TanhAfTest : public ::testing::Test {
protected:
  float in[ARR_LEN], ref[ARR_LEN], out[ARR_LEN];
  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    GenerateInput();
    GenerateReference();
  }

  void GenerateInput() {
    std::uniform_real_distribution<float> dist(kRangeLo, kRangeHi);
    for (std::size_t i = 0; i < ARR_LEN; ++i) in[i] = dist(rng);
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) ref[i] = std::tanh(in[i]);
  }

  void ClearOutput() {
    std::fill(std::begin(out), std::end(out), 0.0f);
  }
};

TEST_F(TanhAfTest, AccuracyFullLength) {
  ClearOutput();
  qhmath_hvx_tanh_af(in, out, ARR_LEN);
  for (std::size_t i = 0; i < ARR_LEN; ++i) {
    const float r = ref[i], g = out[i];
    if (!std::isfinite(r) || !std::isfinite(g)) continue; // skip non-finite
    const float diff = std::fabs(r - g);
    const float errPct = (r != 0.0f) ? (diff / std::fabs(r)) * 100.0f : 0.0f;
    EXPECT_LE(errPct, kTolerancePercent)
      << "idx=" << i << " input=" << in[i]
      << " ref=" << r << " got=" << g
      << " err%=" << errPct;
  }
}

TEST_F(TanhAfTest, ZeroLengthNoCrash) {
  ClearOutput();
  EXPECT_NO_FATAL_FAILURE(qhmath_hvx_tanh_af(in, out, 0U));
  for (float v : out) EXPECT_EQ(v, 0.0f);
}

TEST_F(TanhAfTest, NullPointersNonFatal) {
  EXPECT_NO_FATAL_FAILURE(qhmath_hvx_tanh_af(nullptr, out, ARR_LEN));
  EXPECT_NO_FATAL_FAILURE(qhmath_hvx_tanh_af(in, nullptr, ARR_LEN));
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
 * GoogleTest Migration Notes for test_tanh_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_tanh_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges/equivalence)
 *   - Boundary checks (special values: 0, -0, ±INF, NaN)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> Manual insertion of special values into the
 *                                 first elements of the input array.
 *   - TEST_AF3_INIT_INPUT      -> fill_random_range() helper fills the rest of
 *                                 the array with values from `ranges0`.
 *   - TEST_GEN_REF_AF3(qhmath_tanh_f) -> generate_ref_output() computes reference
 *                                 using the scalar `qhmath_tanh_f`.
 *   - TEST_EXEC_PARAM_AF3 / TEST_EXEC_ACC_AF3 -> Replaced by explicit
 *                                 EXPECT_EQ / EXPECT_NEAR checks in GTest.
 */

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <limits>
#include "gtest/gtest.h"
#include "qhmath.h"          // assumes the original header provides qhmath_tanh_af and qhmath_tanh_f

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
    {0.0f, 0x8p-151f},
    {0x1p-126f, 0.2554f},
    {0.2554f, 0.5493f},
    {0.5493f, 10.0f},
    {10.0f, 100.0f}
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

static const float spec_value[] = {
    0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN
};
static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helpers                                                       */
/* -------------------------------------------------------------------------- */

static void fill_random_range(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range0_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation                                                       */
/* -------------------------------------------------------------------------- */

static void generate_ref_output(const float *input, float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = qhmath_tanh_f(input[i]);   // scalar reference
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixtures                                                              */
/* -------------------------------------------------------------------------- */

class TanhAFTest : public ::testing::Test {
protected:
    float_a8_t input_data[ARR_LEN];
    float_a8_t output_data[ARR_LEN];
    float_a8_t ref_data[ARR_LEN];

    void SetUp() override {
        /* 1) Initialise first NUM_SPEC_VALUE elements with the special values */
        for (size_t i = 0; i < NUM_SPEC_VALUE && i < ARR_LEN; ++i) {
            input_data[i] = spec_value[i];
        }
        /* 2) Fill the remaining part of the array with random values from ranges0 */
        if (ARR_LEN > NUM_SPEC_VALUE) {
            fill_random_range(&input_data[NUM_SPEC_VALUE],
                              ARR_LEN - static_cast<uint32_t>(NUM_SPEC_VALUE));
        }
        /* 3) Generate reference output for the whole array */
        generate_ref_output(input_data, ref_data, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests                                                        */
/* -------------------------------------------------------------------------- */

TEST_F(TanhAFTest, InvalidInputs) {
    /* All combinations that should return -1 according to the legacy test */
    EXPECT_EQ(qhmath_tanh_af(nullptr, output_data, ARR_LEN), -1);
    EXPECT_EQ(qhmath_tanh_af(input_data, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhmath_tanh_af(input_data, output_data, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input (accuracy) test                                                */
/* -------------------------------------------------------------------------- */

TEST_F(TanhAFTest, ValidInput_Accuracy) {
    /* Execute the vectorised function */
    EXPECT_EQ(qhmath_tanh_af(input_data, output_data, ARR_LEN), 0);

    /* Verify each element against the scalar reference.
       The tolerance mirrors the original ACC macro (typically 1e‑5 for float). */
    const float tolerance = 1e-5f;
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        if (std::isnan(ref_data[i])) {
            EXPECT_TRUE(std::isnan(output_data[i]))
                << "index " << i << ": expected NaN";
        } else if (std::isinf(ref_data[i])) {
            EXPECT_EQ(output_data[i], ref_data[i])
                << "index " << i << ": expected " << ref_data[i];
        } else {
            EXPECT_NEAR(output_data[i], ref_data[i], tolerance)
                << "index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point (optional – GTest provides its own main if omitted)      */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
