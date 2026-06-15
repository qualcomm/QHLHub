#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_abs_af.c:
 * ------------------------------------------------
 * Original logic tested qhmath_abs_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (special floating‑point values)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> Manual initialization of first elements with spec_value[]
 *   - TEST_AF3_INIT_INPUT      -> fill_random_range() helper
 *   - TEST_GEN_REF_AF3(qhmath_abs_f) -> generate_ref_output() using scalar qhmath_abs_f
 *   - TEST_EXEC_PARAM_AF3 / TEST_EXEC_ACC_AF3 -> Explicit EXPECT_EQ and element‑wise EXPECT_NEAR checks
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include "qhmath.h"
#include <cmath>

// Neutralize C macros that conflict with C++ names
#ifdef isnan
#undef isnan
#endif
#ifdef isinf
#undef isinf
#endif
#ifdef signbit
#undef signbit
#endif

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
    {-10000.0f, -1000.0f},
    {-1000.0f,  -100.0f},
    { -100.0f,  -31.4f},
    { -31.4f,   -6.28f},
    { -6.28f,   -3.14f},
    { -3.14f,    0.0f},
    {  0.0f,    3.14f},
    {  3.14f,   6.28f},
    {  6.28f,  31.4f},
    { 31.4f,  100.0f},
    {100.0f, 1000.0f},
    {1000.0f,10000.0f}
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

static const float spec_value[] = {
    0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN
};

static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors TEST_AF3_INIT_INPUT)                           */
/* -------------------------------------------------------------------------- */
static void fill_random_range(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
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
        // qhmath_abs_f is the scalar reference implementation
        ref[i] = qhmath_abs_f(in[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class AbsAFTest : public ::testing::Test {
protected:
    float input_data[ARR_LEN];
    float output_data[ARR_LEN];
    float ref_data[ARR_LEN];

    void SetUp() override {
        // Initialise the whole array with random values in the defined ranges
        fill_random_range(input_data, ARR_LEN);
        // Overwrite the first NUM_SPEC_VALUE elements with the special values
        for (size_t i = 0; i < NUM_SPEC_VALUE; ++i) {
            input_data[i] = spec_value[i];
        }
        // Compute reference output for the entire buffer
        generate_ref_output(input_data, ref_data, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(AbsAFTest, InvalidInputs) {
    // 1) input NULL, output valid
    EXPECT_EQ(qhmath_abs_af(nullptr, output_data, ARR_LEN), -1);

    // 2) input valid, output NULL
    EXPECT_EQ(qhmath_abs_af(input_data, nullptr, ARR_LEN), -1);

    // 3) length == 0 (both pointers valid)
    EXPECT_EQ(qhmath_abs_af(input_data, output_data, 0), -1);

    // 4) both pointers NULL, length > 0
    EXPECT_EQ(qhmath_abs_af(nullptr, nullptr, ARR_LEN), -1);

    // 5) both pointers NULL, length == 0
    EXPECT_EQ(qhmath_abs_af(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(AbsAFTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhmath_abs_af(input_data, output_data, ARR_LEN), 0);

    // Verify each element against the reference with a tolerance
    const float tolerance = 1e-5f;   // reasonable for float absolute value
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
/* Entry point for standalone execution                                        */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
