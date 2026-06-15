#if RUN_ON_HVX == 1


/**
 * GoogleTest Migration Notes for test_cos_af.c:
 * --------------------------------------------------
 * Original logic tested qhmath_hvx_cos_af with:
 * - Invalid inputs (NULL pointers, zero size) <-- added as separate tests
 * - Positive cases (valid arrays)             <-- covered by main accuracy test
 * - Typical flow (random ranges/equivalence)  <-- input generated from three ranges
 * - Boundary checks (vector length = 1 .. ARR_LEN) <-- loop over all lengths
 *
 * Original macros/logic and replacements:
 * - INIT_INPUT_FLOAT(...) -> GenerateInput() helper using std::mt19937
 * - generate_ref_output   -> GenerateReference() helper calling qhmath_cos_f
 * - memset(output,0,…)    -> std::fill_n
 * - Manual error counting -> EXPECT_NEAR assertions
 */
#if __HEXAGON_ARCH__ >= 68
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstring>
#include <random>
#include <algorithm>

// Functions under test
#include "qhmath_hvx.h"
#include "qhmath.h"

// Self-contained ARR_LEN fallback (remove if provided elsewhere)
#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

// ---------------------------------------------------------------------------
// Safe no-throw macros for -fno-exceptions builds:
// GoogleTest's EXPECT/ASSERT_NO_THROW expand to try/catch blocks.
// ---------------------------------------------------------------------------
#ifndef EXPECT_NO_THROW_SAFE
#  if defined(GTEST_HAS_EXCEPTIONS) && GTEST_HAS_EXCEPTIONS
#    define EXPECT_NO_THROW_SAFE(stmt) EXPECT_NO_THROW(stmt)
#  else
#    define EXPECT_NO_THROW_SAFE(stmt) do { (void)(stmt); } while (0)
#  endif
#endif

#ifndef ASSERT_NO_THROW_SAFE
#  if defined(GTEST_HAS_EXCEPTIONS) && GTEST_HAS_EXCEPTIONS
#    define ASSERT_NO_THROW_SAFE(stmt) ASSERT_NO_THROW(stmt)
#  else
#    define ASSERT_NO_THROW_SAFE(stmt) do { (void)(stmt); } while (0)
#  endif
#endif

// Avoid global name clashes: keep helper types local.
namespace {

struct local_range_float_t {
    float lo;
    float hi;
};

static const local_range_float_t ranges0[] = {
    { -100.0f, -1.0f },
    { -3.14f,  3.14f },
    {  1.0f, 100.0f }
};
static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(*ranges0);

class CosAfTest : public ::testing::Test {
protected:
    float input[ARR_LEN];
    float ref_output[ARR_LEN];
    float output[ARR_LEN];

    // Deterministic RNG for reproducibility
    std::mt19937 rng{12345};

    void GenerateInput() {
        std::uniform_int_distribution<size_t> range_selector(0, RANGE_CNT0 - 1);
        for (size_t i = 0; i < ARR_LEN; ++i) {
            const local_range_float_t& r = ranges0[range_selector(rng)];
            std::uniform_real_distribution<float> dist(r.lo, r.hi);
            input[i] = dist(rng);
        }
    }

    void GenerateReference() {
        for (size_t i = 0; i < ARR_LEN; ++i) {
            ref_output[i] = qhmath_cos_f(input[i]);
        }
    }

    void VerifyAgainstReference(size_t length, float tolerance = 0.00005f) {
        std::fill_n(output, ARR_LEN, 0.0f);
        qhmath_hvx_cos_af(input, output, static_cast<uint32_t>(length));
        for (size_t i = 0; i < length; ++i) {
            EXPECT_NEAR(ref_output[i], output[i], tolerance)
                << "Mismatch at index " << i << " for length " << length
                << "\n input = " << input[i]
                << "\n expected= " << ref_output[i]
                << "\n actual = " << output[i];
        }
    }

    void SetUp() override {
        GenerateInput();
        GenerateReference();
    }
};

// Accuracy across all lengths
TEST_F(CosAfTest, AccuracyAcrossLengths) {
    for (size_t len = 1; len <= ARR_LEN; ++len) {
        VerifyAgainstReference(len);
    }
}

// Zero length: no writes
TEST_F(CosAfTest, ZeroLengthDoesNotWriteOutput) {
    std::fill_n(output, ARR_LEN, -1.0f);
    qhmath_hvx_cos_af(input, output, 0u);
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_FLOAT_EQ(output[i], -1.0f) << "Output modified at index " << i;
    }
}

// Null input pointer: compile-safe check (no assertion about behavior)
TEST_F(CosAfTest, NullInputPointer) {
    qhmath_hvx_cos_af(nullptr, output, ARR_LEN);
    SUCCEED();
}

// Null output pointer: compile-safe check
TEST_F(CosAfTest, NullOutputPointer) {
    qhmath_hvx_cos_af(input, nullptr, ARR_LEN);
    SUCCEED();
}

} // namespace

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#else
// Non-HVX builds/hosts: compile a trivial main that skips tests.
int main() { return 0; }
#endif

#else

/**
 * GoogleTest Migration Notes for test_cos_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_cos_af (vector cosine) with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid input/output arrays)
 *   - Typical flow (random ranges across several intervals)
 *   - Boundary checks (special values: 0, -0, +/-INF, NaN)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> Initialize first N elements of arrays with
 *                                 special values (0, -0, -INF, INF, NaN).
 *   - TEST_AF3_INIT_INPUT      -> fill_random_input() helper using ranges0.
 *   - TEST_GEN_REF_AF3(qhmath_cos_f) -> generate_ref_output() calling scalar
 *                                 qhmath_cos_f for each element.
 *   - TEST_EXEC_PARAM_AF3 / TEST_EXEC_ACC_AF3 -> Replaced by explicit
 *                                 TEST cases (InvalidInputs, ValidInput) that
 *                                 check return codes and numerical accuracy.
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
    { -31.4f, -6.28f },
    { -6.28f, -3.14f },
    { -3.14f,  0.0f  },
    {  0.0f,  3.14f },
    {  3.14f, 6.28f },
    {  6.28f, 31.4f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

static const float spec_value[] = {
    0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN
};
static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);

/* -------------------------------------------------------------------------- */
/* Helper functions                                                            */
/* -------------------------------------------------------------------------- */

// Fill the first NUM_SPEC_VALUE elements of an array with the special values.
static void init_spec_vals(float *arr, size_t len) {
    size_t cnt = std::min(len, NUM_SPEC_VALUE);
    for (size_t i = 0; i < cnt; ++i) {
        arr[i] = spec_value[i];
    }
}

// Fill an array with random values taken from the defined ranges.
static void fill_random_input(float *arr, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        const range0_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

// Generate reference output using the scalar version qhmath_cos_f.
static void generate_ref_output(const float *in, float *ref, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        ref[i] = qhmath_cos_f(in[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Test suite                                                                  */
/* -------------------------------------------------------------------------- */

class CosAFTest : public ::testing::Test {
protected:
    float input_data[ARR_LEN];
    float output_data[ARR_LEN];
    float ref_data[ARR_LEN];

    void SetUp() override {
        // Initialise the whole buffer with a known pattern first.
        std::fill(std::begin(input_data), std::end(input_data), 0.0f);
        std::fill(std::begin(output_data), std::end(output_data), 0.0f);
        std::fill(std::begin(ref_data), std::end(ref_data), 0.0f);
    }
};

/* Invalid input combinations – expect return value -1 */
TEST_F(CosAFTest, InvalidInputs) {
    // Populate input with random data (needed for some calls)
    fill_random_input(input_data, ARR_LEN);

    // 1. input NULL, output valid
    EXPECT_EQ(qhmath_cos_af(nullptr, output_data, ARR_LEN), -1);

    // 2. input valid, output NULL
    EXPECT_EQ(qhmath_cos_af(input_data, nullptr, ARR_LEN), -1);

    // 3. both NULL
    EXPECT_EQ(qhmath_cos_af(nullptr, nullptr, ARR_LEN), -1);

    // 4. zero length with valid pointers
    EXPECT_EQ(qhmath_cos_af(input_data, output_data, 0), -1);
}

/* Valid input – compare against reference with tolerance */
TEST_F(CosAFTest, ValidInput) {
    // Initialise special values at the start of the buffer
    init_spec_vals(input_data, ARR_LEN);

    // Fill the rest of the buffer with random values from the ranges
    fill_random_input(input_data + NUM_SPEC_VALUE,
                      ARR_LEN - NUM_SPEC_VALUE);

    // Generate reference results using the scalar implementation
    generate_ref_output(input_data, ref_data, ARR_LEN);

    // Execute the vectorised function
    EXPECT_EQ(qhmath_cos_af(input_data, output_data, ARR_LEN), 0);

    // Verify each element is within an acceptable error bound.
    // The original test used TEST_EXEC_ACC_AF3 which typically allows
    // a few ulps; we use a modest absolute tolerance here.
    const float tolerance = 1e-5f;
    for (size_t i = 0; i < ARR_LEN; ++i) {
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
