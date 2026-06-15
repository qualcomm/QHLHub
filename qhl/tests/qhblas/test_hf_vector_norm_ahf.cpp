#if RUN_ON_HVX == 1
#if __HEXAGON_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79
/**
 * GoogleTest Migration Notes for test_hf_vector_norm_ahf.c:
 * -------------------------------------------------------
 * Original logic tested qhblas_hvx_hf_vector_norm_ahf with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, compare against scalar reference)
 *   - Typical flow (random ranges for __fp16 values)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT16          -> fill_random_range_fp16() helper
 *   - TEST_INVALID_INPUT_A1      -> Explicit EXPECT_EQ checks for each invalid scenario
 *   - TEST_INPUT_SCALAR_QFLOAT16 -> generate_ref_output() helper + EXPECT_NEAR on scalar result
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhblas_hvx.h"
#include "qhmath.h"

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
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper for __fp16 (mirrors INIT_INPUT_FLOAT16)                */
/* -------------------------------------------------------------------------- */
static void fill_random_range_fp16(__fp16 *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_float_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        float val = r.lo + rnd * (r.hi - r.lo);
        arr[i] = static_cast<__fp16>(val);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static float generate_ref_output(const __fp16 *in, uint32_t size) {
    float sum_sq = 0.0f;
    for (uint32_t i = 0; i < size; ++i) {
        float v = static_cast<float>(in[i]);
        sum_sq += v * v;
    }
    return qhmath_sqrt_f(sum_sq);
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class HfVectorNormAHFTest : public ::testing::Test {
protected:
    __fp16 input_arr[ARR_LEN];
    __fp16 output;   // scalar output stored as __fp16 (function writes to __fp16*)

    void SetUp() override {
        fill_random_range_fp16(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_invalid entries with expect_res = -1)   */
/* -------------------------------------------------------------------------- */
TEST_F(HfVectorNormAHFTest, InvalidInputs) {
    // 1) valid input, valid output, length == 0
    EXPECT_EQ(qhblas_hvx_hf_vector_norm_ahf(input_arr, &output, 0), -1);

    // 2) valid input, NULL output, non‑zero length
    EXPECT_EQ(qhblas_hvx_hf_vector_norm_ahf(input_arr, nullptr, ARR_LEN), -1);

    // 3) valid input, NULL output, length == 0
    EXPECT_EQ(qhblas_hvx_hf_vector_norm_ahf(input_arr, nullptr, 0), -1);

    // 4) NULL input, valid output, non‑zero length
    EXPECT_EQ(qhblas_hvx_hf_vector_norm_ahf(nullptr, &output, ARR_LEN), -1);

    // 5) NULL input, valid output, length == 0
    EXPECT_EQ(qhblas_hvx_hf_vector_norm_ahf(nullptr, &output, 0), -1);

    // 6) NULL input, NULL output, non‑zero length
    EXPECT_EQ(qhblas_hvx_hf_vector_norm_ahf(nullptr, nullptr, ARR_LEN), -1);

    // 7) NULL input, NULL output, length == 0
    EXPECT_EQ(qhblas_hvx_hf_vector_norm_ahf(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(HfVectorNormAHFTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_hf_vector_norm_ahf(input_arr, &output, ARR_LEN), 0);

    // Compute reference result
    float ref = generate_ref_output(input_arr, ARR_LEN);

    // Compare scalar result with tolerance (original macro used 0.3f)
    const float tolerance = 0.3f;
    EXPECT_NEAR(static_cast<float>(output), ref, tolerance)
        << "Mismatch between function output and reference value";
}

/* -------------------------------------------------------------------------- */
/* Entry point for standalone execution                                        */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else /* __HEXAGON_ARCH__ >= 68 */
#include <stdio.h>
int main()
{
    printf("Not supported!\n");
    return 0;
}
#endif /* __HEXAGON_ARCH__ >= 68 */
#else
int main() { return 0; }
#endif
