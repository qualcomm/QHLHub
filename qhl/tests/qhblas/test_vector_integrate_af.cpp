#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_integrate_af.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_vector_integrate_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (size zero)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT          -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A1    -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_AF_T          -> generate_ref_output() + element‑wise EXPECT_NEAR checks
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhmath.h"
#include "qhblas_hvx.h"

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_float_t {
    float lo;
    float hi;
};

static const range_float_t ranges0[] = {
    { -1000.0f, -100.0f },
    { -100.0f,   100.0f },
    {  100.0f,  1000.0f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_FLOAT)                             */
/* -------------------------------------------------------------------------- */
static void fill_random_range(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_float_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (cumulative sum)                                      */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const float *in, float *ref, uint32_t len) {
    float sum = 0.0f;
    for (uint32_t i = 0; i < len; ++i) {
        sum += in[i];
        ref[i] = sum;
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorIntegrateAFTest : public ::testing::Test {
protected:
    float input_arr[ARR_LEN];
    float output[ARR_LEN];
    float ref_output[ARR_LEN];

    void SetUp() override {
        /* initialise input with random values in the defined ranges */
        fill_random_range(input_arr, ARR_LEN);
        /* compute reference cumulative sum */
        generate_ref_output(input_arr, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorIntegrateAFTest, InvalidInputs) {
    // 1) size == 0, valid pointers
    EXPECT_EQ(qhblas_hvx_vector_integrate_af(input_arr, output, 0), -1);

    // 2) output == NULL, size > 0
    EXPECT_EQ(qhblas_hvx_vector_integrate_af(input_arr, nullptr, ARR_LEN), -1);

    // 3) output == NULL, size == 0
    EXPECT_EQ(qhblas_hvx_vector_integrate_af(input_arr, nullptr, 0), -1);

    // 4) input == NULL, output valid, size > 0
    EXPECT_EQ(qhblas_hvx_vector_integrate_af(nullptr, output, ARR_LEN), -1);

    // 5) input == NULL, output valid, size == 0
    EXPECT_EQ(qhblas_hvx_vector_integrate_af(nullptr, output, 0), -1);

    // 6) both pointers NULL, size > 0
    EXPECT_EQ(qhblas_hvx_vector_integrate_af(nullptr, nullptr, ARR_LEN), -1);

    // 7) both pointers NULL, size == 0
    EXPECT_EQ(qhblas_hvx_vector_integrate_af(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorIntegrateAFTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_integrate_af(input_arr, output, ARR_LEN), 0);

    // Verify each element against the reference with a tolerance
   const float tolerance = 0.02f;    // adjust as appropriate for the implementation
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(output[i], ref_output[i], tolerance) << "index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Entry point for standalone execution                                        */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
