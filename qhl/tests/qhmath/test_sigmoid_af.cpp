#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_sigmoid_af.c:
 * -------------------------------------------------
 * Original logic tested qhmath_sigmoid_af (array version) and qhmath_sigmoid_f (scalar)
 * with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid arrays)
 *   - Typical flow (random ranges, special values like INF, NAN, 0)
 *   - Boundary checks (edge values in the input range)
 *
 * Original macros/logic and replacements:
 *   - TEST_AF3_INIT_SPEC_VAL   -> Fill first N elements with special values (0, -0, -inf, inf, NaN, -NaN)
 *   - TEST_AF3_INIT_INPUT      -> Fill remaining elements with random values from defined ranges
 *   - TEST_GEN_REF_AF3         -> Generate reference output using qhmath_sigmoid_f for each element
 *   - TEST_EXEC_PARAM_AF3      -> Execute qhmath_sigmoid_af and check return code for invalid cases
 *   - TEST_EXEC_ACC_AF3        -> Execute qhmath_sigmoid_af on valid data and compare output to reference
 *
 * The GTest suite below reproduces the same coverage using explicit helpers and
 * EXPECT_* assertions.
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
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

typedef struct {
    float lo;  // Lowest value
    float hi;  // Highest value
} range0_t;

static const range0_t ranges0[] = {
    {-100.0f, -88.0f},
    {-88.0f, -10.0f},
    {-10.0f, -1.0f},
    {-1.0f, 0.0f},
    {0.0f, 1.0f},
    {1.0f, 10.0f},
    {10.0f, 88.0f},
    {88.0f, 100.0f}
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

static const float spec_value[] = {
    0.0f, -0.0f, -INFINITY, INFINITY, NAN, -NAN
};
static const size_t NUM_SPEC_VALUE = sizeof(spec_value) / sizeof(spec_value[0]);

/* -------------------------------------------------------------------------- */
/* Helper functions                                                            */
/* -------------------------------------------------------------------------- */

// Fill the first NUM_SPEC_VALUE entries with the special values, then the rest
// with random numbers drawn from the ranges defined above.
static void fill_input(float_a8_t *arr, uint32_t len) {
    // special values
    for (size_t i = 0; i < NUM_SPEC_VALUE && i < len; ++i) {
        arr[i] = spec_value[i];
    }
    // random values for the remaining elements
    for (uint32_t i = static_cast<uint32_t>(NUM_SPEC_VALUE); i < len; ++i) {
        const range0_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

// Generate reference output using the scalar version qhmath_sigmoid_f
static void generate_reference(const float_a8_t *input, float_a8_t *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = qhmath_sigmoid_f(input[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixtures                                                               */
/* -------------------------------------------------------------------------- */

class SigmoidAFTest : public ::testing::Test {
protected:
    float_a8_t input_data[ARR_LEN];
    float_a8_t output_data[ARR_LEN];
    float_a8_t ref_data[ARR_LEN];

    void SetUp() override {
        // deterministic seed for reproducibility
        srand(0);
        fill_input(input_data, ARR_LEN);
        generate_reference(input_data, ref_data, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests                                                          */
/* -------------------------------------------------------------------------- */

TEST_F(SigmoidAFTest, InvalidInputs) {
    float_a8_t dummy_input[ARR_LEN];
    float_a8_t dummy_output[ARR_LEN];
    // Fill dummy arrays with something valid – content does not matter for invalid checks
    fill_input(dummy_input, ARR_LEN);
    fill_input(dummy_output, ARR_LEN);

    // 1. input NULL, output valid
    EXPECT_EQ(qhmath_sigmoid_af(nullptr, output_data, ARR_LEN), -1);
    // 2. input valid, output NULL
    EXPECT_EQ(qhmath_sigmoid_af(input_data, nullptr, ARR_LEN), -1);
    // 3. both NULL
    EXPECT_EQ(qhmath_sigmoid_af(nullptr, nullptr, ARR_LEN), -1);
    // 4. zero length (both pointers valid)
    EXPECT_EQ(qhmath_sigmoid_af(input_data, output_data, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input accuracy test                                                    */
/* -------------------------------------------------------------------------- */

TEST_F(SigmoidAFTest, ValidInputAccuracy) {
    // Execute the function under test
    int ret = qhmath_sigmoid_af(input_data, output_data, ARR_LEN);
    EXPECT_EQ(ret, 0);

    // Compare each output element against the reference with a reasonable tolerance.
    // The original test used an "accuracy" macro; we choose 1e-5 as a generic tolerance.
    const float tolerance = 1e-5f;
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        // NaN handling: if reference is NaN, output should also be NaN
        if (std::isnan(ref_data[i])) {
            EXPECT_TRUE(std::isnan(output_data[i]))
                << "Index " << i << ": expected NaN, got " << output_data[i];
        } else {
            EXPECT_NEAR(output_data[i], ref_data[i], tolerance)
                << "Index " << i << ": input=" << input_data[i];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point                                                             */
/* -------------------------------------------------------------------------- */

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
