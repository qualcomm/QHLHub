#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_tan_af.cpp
 * @brief
 *   GoogleTest wrapper for qhmath_hvx_tan_af accuracy tests.
 *
 * @details
 *   - Input ranges: { [-6.3,-1.0], [-1.0,1.0], [1.0,6.3] } (from original .c).
 *   - Vector-length sweep 1..ARR_LEN; absolute tolerance = 0.1f.
 *   - Skips checks when reference or output is not finite (NaN/inf), mirroring
 *     the original `error > tolerance` behavior with NaN.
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
#include <vector>

extern "C" {
#include "qhmath_hvx.h"
}

#ifndef ARR_LEN
static constexpr std::size_t ARR_LEN = 256;
#endif

namespace {
struct RangeF { float lo; float hi; };

// From the original C test.  // turn20search1
static const RangeF kRanges[] = {
  { -6.3f, -1.0f },
  { -1.0f,  1.0f },
  {  1.0f,  6.3f },
};
static constexpr std::size_t kRangeCount = sizeof(kRanges)/sizeof(kRanges[0]);

static constexpr float kTolerance = 0.1f;  // turn20search1
} // namespace

class TanAfTest : public ::testing::Test {
protected:
  std::vector<float> in, ref, out;
  std::mt19937 rng{ std::random_device{}() };

  void SetUp() override {
    in.resize(ARR_LEN);
    ref.resize(ARR_LEN);
    out.resize(ARR_LEN);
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
      ref[i] = std::tanf(in[i]);
    }
  }
};

TEST_F(TanAfTest, AccuracyAcrossLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(out.begin(), out.end(), 0.0f);
    int ret = qhmath_hvx_tan_af(in.data(), out.data(), len);
    ASSERT_EQ(ret, 0);

    for (uint32_t i = 0; i < len; ++i) {
      const float r = ref[i];
      const float g = out[i];

      // Skip if reference or output is not finite (NaN/inf).
      if (!std::isfinite(r) || !std::isfinite(g)) {
        SCOPED_TRACE(::testing::Message()
          << "idx=" << i << " len=" << len << " input=" << in[i]
          << " ref=" << r << " got=" << g << " (skipped non-finite)");
        continue;
      }

      const float err = std::fabs(r - g);
      EXPECT_LE(err, kTolerance)
        << "idx=" << i << " len=" << len
        << " input=" << in[i]
        << " ref=" << r << " got=" << g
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
 * GoogleTest Migration Notes for test_tan_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_tan_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges across several intervals)
 *   - Boundary checks (special values: 0, -0, +/-INF, NaN)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> InitSpecialValues() helper
 *   - TEST_AF3_INIT_INPUT      -> FillRandom() helper (uses ranges0)
 *   - TEST_GEN_REF_AF3         -> GenerateReference() helper (scalar qhmath_tan_f)
 *   - TEST_EXEC_PARAM_AF3 / TEST_EXEC_ACC_AF3 -> Direct calls to qhmath_tan_af
 *   - Loops over test_data    -> Explicit TEST cases (InvalidInputs, ValidInput)
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhmath.h"          // Function prototypes for qhmath_tan_af / qhmath_tan_f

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
    { -128000.0f, -31.4f },
    { -31.4f,    -6.28f },
    { -6.28f,    -3.14f },
    { -3.14f,     0.0f },
    {  0.0f,      3.14f },
    {  3.14f,     6.28f },
    {  6.28f,    31.4f },
    { 31.4f,   128000.0f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (covers the same intervals as the legacy test)        */
/* -------------------------------------------------------------------------- */
static void FillRandom(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range0_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Initialise the first N elements with the special values used in legacy   */
/* -------------------------------------------------------------------------- */
static const float spec_value[] = { 0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN };

static void InitSpecialValues(float *arr, uint32_t count) {
    uint32_t n = std::min<uint32_t>(count, static_cast<uint32_t>(sizeof(spec_value)/sizeof(spec_value[0])));
    for (uint32_t i = 0; i < n; ++i) {
        arr[i] = spec_value[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation using the scalar version of tan                     */
/* -------------------------------------------------------------------------- */
static void GenerateReference(const float *in, float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        // qhmath_tan_f is the scalar reference implementation
        ref[i] = qhmath_tan_f(in[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixtures (none needed – we use simple TEST cases)                    */
/* -------------------------------------------------------------------------- */

/* --------------------------- Invalid input tests -------------------------- */
TEST(TanAF, InvalidInputs) {
    float input[ARR_LEN];
    float output[ARR_LEN];
    FillRandom(input, ARR_LEN);
    FillRandom(output, ARR_LEN);

    // 1) input NULL
    EXPECT_EQ(qhmath_tan_af(nullptr, output, ARR_LEN), -1);

    // 2) output NULL
    EXPECT_EQ(qhmath_tan_af(input, nullptr, ARR_LEN), -1);

    // 3) length == 0 (both pointers valid)
    EXPECT_EQ(qhmath_tan_af(input, output, 0), -1);

    // 4) input NULL, length == 0
    EXPECT_EQ(qhmath_tan_af(nullptr, output, 0), -1);

    // 5) output NULL, length == 0
    EXPECT_EQ(qhmath_tan_af(input, nullptr, 0), -1);

    // 6) both NULL, non‑zero length
    EXPECT_EQ(qhmath_tan_af(nullptr, nullptr, ARR_LEN), -1);
}

/* --------------------------- Valid input test ---------------------------- */
TEST(TanAF, ValidInput) {
    float input[ARR_LEN];
    float output[ARR_LEN];
    float reference[ARR_LEN];

    // Initialise first few elements with the special values used by the legacy test
    InitSpecialValues(input, static_cast<uint32_t>(sizeof(spec_value)/sizeof(spec_value[0])));

    // Fill the remainder with random values from the defined ranges
    FillRandom(input + static_cast<uint32_t>(sizeof(spec_value)/sizeof(spec_value[0])),
                ARR_LEN - static_cast<uint32_t>(sizeof(spec_value)/sizeof(spec_value[0])));

    // Generate reference results using the scalar implementation
    GenerateReference(input, reference, ARR_LEN);

    // Execute the vectorised function under test
    EXPECT_EQ(qhmath_tan_af(input, output, ARR_LEN), 0);

    // Compare each element – tolerance chosen to match typical DSP accuracy requirements
    const float tolerance = 1e-5f;   // adjust if the library specifies a different bound
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        // NaN comparisons: both should be NaN
        if (std::isnan(reference[i])) {
            EXPECT_TRUE(std::isnan(output[i])) << "index " << i << " expected NaN";
        } else {
            EXPECT_NEAR(output[i], reference[i], tolerance) << "index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point for the test binary                                        */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    // Seed the RNG for reproducibility (optional)
    srand(0);
    return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
