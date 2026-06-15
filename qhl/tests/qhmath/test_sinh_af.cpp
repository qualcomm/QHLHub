#if RUN_ON_HVX == 1


/**
 *=============================================================================
 * @file
 *   test_sinh_af.cpp
 * @brief
 *   GoogleTest wrapper for qhmath_hvx_sinh_af accuracy tests.
 *
 * @details
 *   - Range: { [-80, 80] } (matches original .c).                 // turn12search1
 *   - Vector-length sweep (original loops effectively only ARR_LEN).
 *   - Reference uses scalar std::sinh().
 *   - Check uses percent error: |ref - got| / |ref| * 100 > 5% -> fail,   // turn12search1
 *     matching the original threshold.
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
static const RangeF kRange = { -80.0f, 80.0f }; // from test_sinh_af.c // turn12search1
static constexpr float kPercentThreshold = 5.0f; // original threshold  // turn12search1
} // namespace

class SinhAfTest : public ::testing::Test {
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
    std::uniform_real_distribution<float> dist(kRange.lo, kRange.hi);
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      in[i] = dist(rng);
    }
  }

  void GenerateReference() {
    for (std::size_t i = 0; i < ARR_LEN; ++i) {
      ref[i] = std::sinh(in[i]); // matches original reference // turn12search1
    }
  }
};

TEST_F(SinhAfTest, AccuracyPercentThreshold) {
  // Original .c runs only for ARR_LEN; we additionally allow len sweep == ARR_LEN.
  const uint32_t len = static_cast<uint32_t>(ARR_LEN);
  std::fill(out.begin(), out.end(), 0.0f);
  qhmath_hvx_sinh_af(in.data(), out.data(), len);

  for (uint32_t i = 0; i < len; ++i) {
    const float r = ref[i];
    const float g = out[i];

    // Avoid divide-by-zero: if |ref| == 0, percent error is 0 by definition here.
    const float denom = std::fabs(r);
    const float pct_err = (denom > 0.0f) ? (std::fabs(r - g) / denom) * 100.0f : 0.0f;

    EXPECT_LE(pct_err, kPercentThreshold)
      << "idx=" << i << " len=" << len
      << " x=" << in[i]
      << " ref=" << r << " got=" << g
      << " percent_err=" << pct_err;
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
 * GoogleTest Migration Notes for test_sinh_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_sinh_af (vectorized sinh) with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid input/output arrays)
 *   - Typical flow (random ranges across several intervals)
 *   - Boundary checks (special floating‑point values: 0, -0, INF, -INF, NaN)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> Manual initialization of the first
 *                                 elements of the input array with the
 *                                 special values list.
 *   - TEST_AF3_INIT_INPUT      -> fill_random() helper that populates the
 *                                 array using the defined ranges0.
 *   - TEST_GEN_REF_AF3         -> generate_ref_output() helper that calls
 *                                 the scalar reference qhmath_sinh_f.
 *   - TEST_EXEC_PARAM_AF3 /    -> Direct call to qhmath_sinh_af inside
 *     TEST_EXEC_ACC_AF3        -> TEST cases with EXPECT_EQ / EXPECT_NEAR.
 *   - Loops over sizes / test_data -> Explicit test cases written as
 *                                      separate TEST blocks.
 */

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstdio>
#include <gtest/gtest.h>
#include "qhmath.h"   // Header that declares qhmath_sinh_af and qhmath_sinh_f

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
    {0.0f,      0.0002f},
    {0.0002f,   0.2f},
    {0.2f,      0.69f},
    {0.69f,    10.0f},
    {10.0f,    88.72f},
    {88.72f,  200.0f}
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
        // Cycle through the defined ranges
        const range0_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors TEST_GEN_REF_AF3)                             */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const float *in, float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = qhmath_sinh_f(in[i]);   // scalar reference
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class SinhAFTest : public ::testing::Test {
protected:
    float input_data[ARR_LEN];
    float output_data[ARR_LEN];
    float ref_data[ARR_LEN];

    void SetUp() override {
        // Initialise the first NUM_SPEC_VALUE elements with the special values
        for (size_t i = 0; i < NUM_SPEC_VALUE && i < ARR_LEN; ++i) {
            input_data[i] = spec_value[i];
        }
        // Fill the remainder with random values from the defined ranges
        if (ARR_LEN > NUM_SPEC_VALUE) {
            fill_random(input_data + NUM_SPEC_VALUE,
                        ARR_LEN - static_cast<uint32_t>(NUM_SPEC_VALUE));
        }
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors the test_data entries with expect_res = -1)   */
/* -------------------------------------------------------------------------- */
TEST_F(SinhAFTest, InvalidInputs) {
    // 1) nullptr output
    EXPECT_EQ(qhmath_sinh_af(input_data, nullptr, ARR_LEN), -1);

    // 2) nullptr input
    EXPECT_EQ(qhmath_sinh_af(nullptr, output_data, ARR_LEN), -1);

    // 3) zero length (both pointers valid)
    EXPECT_EQ(qhmath_sinh_af(input_data, output_data, 0), -1);

    // 4) both pointers nullptr, non‑zero length
    EXPECT_EQ(qhmath_sinh_af(nullptr, nullptr, ARR_LEN), -1);

    // 5) both pointers nullptr, zero length
    EXPECT_EQ(qhmath_sinh_af(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input accuracy test (mirrors the positive test case)                 */
/* -------------------------------------------------------------------------- */
TEST_F(SinhAFTest, ValidInputAccuracy) {
    // Generate reference results using the scalar implementation
    generate_ref_output(input_data, ref_data, ARR_LEN);

    // Execute the vectorized function
    EXPECT_EQ(qhmath_sinh_af(input_data, output_data, ARR_LEN), 0);

    // Verify each element is within an acceptable tolerance.
    // The original test used a macro for tolerance; we choose 1e-5 here.
    const float tolerance = 1e-5f;
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        // For NaN and infinities, direct comparison is appropriate
        if (std::isnan(ref_data[i])) {
            EXPECT_TRUE(std::isnan(output_data[i]))
                << "Mismatch at index " << i << ": expected NaN";
        } else if (std::isinf(ref_data[i])) {
            EXPECT_EQ(std::signbit(ref_data[i]), std::signbit(output_data[i]))
                << "Mismatch at index " << i << ": sign of infinity differs";
            EXPECT_TRUE(std::isinf(output_data[i]))
                << "Mismatch at index " << i << ": expected infinity";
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
    return RUN_ALL_TESTS();
}

#endif // RUN_ON_HVX == 1
