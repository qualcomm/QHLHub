#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_max_af.c:
 * ---------------------------------------------------
 * Original logic tested qhblas_hvx_vector_max_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (array length extremes)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT                -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A2          -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_QFLOAT32_A2_T       -> Valid‑input test with reference generation and element‑wise EXPECT_NEAR
 *   - generate_ref_output            -> generate_ref_output() helper (scalar max)
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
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
/* Reference generation (scalar max)                                          */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const float *a1, const float *a2,
                                float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = (a1[i] > a2[i]) ? a1[i] : a2[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorMaxAFTest : public ::testing::Test {
protected:
    float input_arr1[ARR_LEN];
    float input_arr2[ARR_LEN];
    float output[ARR_LEN];
    float ref_output[ARR_LEN];

    void SetUp() override {
        fill_random_range(input_arr1, ARR_LEN);
        fill_random_range(input_arr2, ARR_LEN);
        generate_ref_output(input_arr1, input_arr2, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMaxAFTest, InvalidInputs) {
    // 1) length == 0, pointers valid
    EXPECT_EQ(qhblas_hvx_vector_max_af(input_arr1, input_arr2, output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_vector_max_af(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 3) first input pointer NULL
    EXPECT_EQ(qhblas_hvx_vector_max_af(nullptr, input_arr2, output, ARR_LEN), -1);

    // 4) second input pointer NULL
    EXPECT_EQ(qhblas_hvx_vector_max_af(input_arr1, nullptr, output, ARR_LEN), -1);

    // 5) both input pointers NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_max_af(nullptr, nullptr, output, ARR_LEN), -1);

    // 6) both input pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_max_af(nullptr, nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMaxAFTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_max_af(input_arr1, input_arr2, output, ARR_LEN), 0);

    // Verify each element against the reference with a tolerance
    const float tolerance = 1e-5f;   // reasonable for float max
    for (size_t i = 0; i < ARR_LEN; ++i) {
        if (std::isnan(ref_output[i])) {
            EXPECT_TRUE(std::isnan(output[i]))
                << "index " << i << ": expected NaN";
        } else if (std::isinf(ref_output[i])) {
            EXPECT_TRUE(std::isinf(output[i]) &&
                        (std::signbit(ref_output[i]) == std::signbit(output[i])))
                << "index " << i << ": expected " << ref_output[i];
        } else {
            EXPECT_NEAR(output[i], ref_output[i], tolerance)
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
#else
int main() { return 0; }
#endif
