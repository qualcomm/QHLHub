#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_sin_af.cpp
 * @brief
 *   GoogleTest wrapper for qhmath_hvx_sin_af accuracy tests.
 *
 * @details
 *   - Ranges: { [-100,-1], [-3.14,3.14], [1,100] } (matches original .c). // turn12search2
 *   - Vector-length sweep 1..ARR_LEN; absolute tolerance = 0.000016f.      // turn12search2
 *   - Reference uses scalar sinf() (parity with original).                  // turn12search2
 *   - Architecture guard and main() preserved.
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

static const RangeF kRanges[] = {
  { -100.0f, -1.0f },
  { -3.14f,  3.14f },
  {  1.0f, 100.0f },
}; // from test_sin_af.c                        // turn12search2
static constexpr std::size_t kRangeCount = sizeof(kRanges) / sizeof(kRanges[0]);

static constexpr float kTolerance = 0.000016f; // original tolerance // turn12search2
} // namespace

class SinAfTest : public ::testing::Test {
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
      ref[i] = std::sinf(in[i]); // matches original reference // turn12search2
    }
  }
};

TEST_F(SinAfTest, AccuracyAcrossLengths) {
  for (uint32_t len = 1; len <= ARR_LEN; ++len) {
    std::fill(out.begin(), out.end(), 0.0f);
    qhmath_hvx_sin_af(in.data(), out.data(), len);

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
 * GoogleTest Migration Notes for test_sin_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_sin_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges, special values)
 *   - Boundary checks (edge values like INF, NAN)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> Initialize first N elements with special values manually
 *   - TEST_AF3_INIT_INPUT      -> fill_random() helper using ranges0
 *   - TEST_GEN_REF_AF3(qhmath_sin_f) -> generate_ref_output() calling scalar qhmath_sin_f
 *   - TEST_EXEC_PARAM_AF3 / TEST_EXEC_ACC_AF3 -> Direct calls to qhmath_sin_af with EXPECT_* checks
 */

#include "qhmath.h"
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
typedef struct {
    float lo;
    float hi;
} range0_t;

static const range0_t ranges0[] = {
    { -31.4f, -6.28f },
    { -6.28f, -3.14f },
    { -3.14f,  0.0f  },
    {  0.0f,  3.14f },
    {  3.14f,  6.28f },
    {  6.28f, 31.4f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

static const float spec_value[] = {
    0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN
};
static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (uses the defined ranges)                               */
/* -------------------------------------------------------------------------- */
static void fill_random(float_a8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range0_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Initialise first NUM_SPEC_VALUE elements with special values               */
/* -------------------------------------------------------------------------- */
static void init_spec_values(float_a8_t *arr) {
    for (size_t i = 0; i < NUM_SPEC_VALUE; ++i) {
        arr[i] = spec_value[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation using scalar version                                 */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const float_a8_t *input,
                                float_a8_t *ref,
                                uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = qhmath_sin_f(input[i]);   // scalar reference
    }
}

/* -------------------------------------------------------------------------- */
/* Test suite for qhmath_sin_af                                                */
/* -------------------------------------------------------------------------- */
class SinAFTest : public ::testing::Test {
protected:
    float_a8_t input_data[ARR_LEN];
    float_a8_t output_data[ARR_LEN];
    float_a8_t ref_data[ARR_LEN];

    void SetUp() override {
        // Fill with random values; special values will be overwritten later
        fill_random(input_data, ARR_LEN);
        // Ensure the first few elements contain the special cases
        init_spec_values(input_data);
    }
};

/* --------------------------- Invalid inputs ------------------------------- */
TEST_F(SinAFTest, InvalidInputs) {
    // 1) nullptr input, valid output pointer
    EXPECT_EQ(qhmath_sin_af(nullptr, output_data, ARR_LEN), -1);

    // 2) valid input, nullptr output pointer
    EXPECT_EQ(qhmath_sin_af(input_data, nullptr, ARR_LEN), -1);

    // 3) zero length
    EXPECT_EQ(qhmath_sin_af(input_data, output_data, 0), -1);
}

/* --------------------------- Valid input -------------------------------- */
TEST_F(SinAFTest, ValidInput) {
    // Generate reference using scalar implementation
    generate_ref_output(input_data, ref_data, ARR_LEN);

    // Execute the vectorised function
    EXPECT_EQ(qhmath_sin_af(input_data, output_data, ARR_LEN), 0);

    // Verify each element is within an acceptable tolerance
    const float tolerance = 1e-5f;
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        // For NaN/Inf we compare using isnan/isinf semantics
        if (std::isnan(ref_data[i])) {
            EXPECT_TRUE(std::isnan(output_data[i]))
                << "Index " << i << ": expected NaN";
        } else if (std::isinf(ref_data[i])) {
            EXPECT_TRUE(std::isinf(output_data[i]) && (std::signbit(ref_data[i]) == std::signbit(output_data[i])))
                << "Index " << i << ": expected " << (std::signbit(ref_data[i]) ? "-Inf" : "Inf");
        } else {
            EXPECT_NEAR(output_data[i], ref_data[i], tolerance)
                << "Index " << i;
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point (optional – GTest provides its own main if omitted)       */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
