#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_hf_vector_self_max_ahf.c:
 * ------------------------------------------------------------
 * Original logic tested qhblas_hvx_hf_vector_self_max_ahf with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, expected return 0)
 *   - Typical flow (random values drawn from several float ranges)
 *   - Boundary checks (max value computation)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT16          -> fill_random_range_fp16() helper
 *   - TEST_INVALID_INPUT_A1      -> Explicit EXPECT_EQ checks for each invalid scenario
 *   - TEST_INPUT_SCALAR_QFLOAT16 -> Call function, compare output with generate_ref_max()
 *   - generate_ref_output        -> generate_ref_max() helper (scalar reference)
 */
#if __HEXAGON_ARCH__ >= 68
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
// FIXED: Changed return type from __fp16 to float to avoid ABI errors.
static float generate_ref_max(const __fp16 *in, uint32_t len) {
    float max_val = static_cast<float>(in[0]);
    for (uint32_t i = 1; i < len; ++i) {
        float val = static_cast<float>(in[i]);
        if (val > max_val) {
            max_val = val;
        }
    }
    return max_val;
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class HfVectorSelfMaxAHFTest : public ::testing::Test {
protected:
    __fp16 input_arr[ARR_LEN];
    __fp16 output;          // scalar output as per legacy test
    __fp16 ref_output;      // reference scalar max

    void SetUp() override {
        fill_random_range_fp16(input_arr, ARR_LEN);
        // Cast the float result back to __fp16 for storage/comparison
        ref_output = static_cast<__fp16>(generate_ref_max(input_arr, ARR_LEN));
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(HfVectorSelfMaxAHFTest, InvalidInputs) {
    // 1) valid input, valid output pointer, length == 0  -> expect -1
    EXPECT_EQ(qhblas_hvx_hf_vector_self_max_ahf(input_arr, &output, 0), -1);

    // 2) valid input, output NULL, length > 0 -> expect -1
    EXPECT_EQ(qhblas_hvx_hf_vector_self_max_ahf(input_arr, nullptr, ARR_LEN), -1);

    // 3) valid input, output NULL, length == 0 -> expect -1
    EXPECT_EQ(qhblas_hvx_hf_vector_self_max_ahf(input_arr, nullptr, 0), -1);

    // 4) input NULL, valid output, length > 0 -> expect -1
    EXPECT_EQ(qhblas_hvx_hf_vector_self_max_ahf(nullptr, &output, ARR_LEN), -1);

    // 5) input NULL, valid output, length == 0 -> expect -1
    EXPECT_EQ(qhblas_hvx_hf_vector_self_max_ahf(nullptr, &output, 0), -1);

    // 6) input NULL, output NULL, length > 0 -> expect -1
    EXPECT_EQ(qhblas_hvx_hf_vector_self_max_ahf(nullptr, nullptr, ARR_LEN), -1);

    // 7) input NULL, output NULL, length == 0 -> expect -1
    EXPECT_EQ(qhblas_hvx_hf_vector_self_max_ahf(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(HfVectorSelfMaxAHFTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_hf_vector_self_max_ahf(input_arr, &output, ARR_LEN), 0);

    // Compare the scalar result with the reference value.
    // Use a tolerance appropriate for half‑precision (≈1e-3).
    const float tolerance = 1e-3f;
    EXPECT_NEAR(static_cast<float>(output), static_cast<float>(ref_output), tolerance);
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
