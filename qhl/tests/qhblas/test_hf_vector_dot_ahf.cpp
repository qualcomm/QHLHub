#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_hf_vector_dot_ahf.c:
 * -------------------------------------------------------
 * Original logic tested qhblas_hvx_hf_vector_dot_ahf with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (length == ARR_LEN)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT16          -> fill_random_range_fp16() helper
 *   - TEST_INVALID_INPUT_A2      -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_SCALAR_QFLOAT16 -> generate_ref_output() helper + EXPECT_NEAR on scalar result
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
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper for __fp16 arrays (mirrors INIT_INPUT_FLOAT16)          */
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
static float generate_ref_output(const __fp16 *a, const __fp16 *b, uint32_t len) {
    float acc = 0.0f;
    for (uint32_t i = 0; i < len; ++i) {
        acc += static_cast<float>(a[i]) * static_cast<float>(b[i]);
    }
    return acc;
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class HfVectorDotAhfTest : public ::testing::Test {
protected:
    __fp16 input_arr1[ARR_LEN];
    __fp16 input_arr2[ARR_LEN];
    __fp16 output;          // scalar output
    float  ref_output;      // reference result in float

    void SetUp() override {
        // Ensure consistent random seed for reproducible failures if any
        srand(42); 
        fill_random_range_fp16(input_arr1, ARR_LEN);
        fill_random_range_fp16(input_arr2, ARR_LEN);
        ref_output = generate_ref_output(input_arr1, input_arr2, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(HfVectorDotAhfTest, InvalidInputs) {
    // 1) valid inputs, output pointer NULL
    EXPECT_EQ(qhblas_hvx_hf_vector_dot_ahf(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 2) length == 0, output valid
    EXPECT_EQ(qhblas_hvx_hf_vector_dot_ahf(input_arr1, input_arr2, &output, 0), -1);

    // 3) first input NULL
    EXPECT_EQ(qhblas_hvx_hf_vector_dot_ahf(nullptr, input_arr2, &output, ARR_LEN), -1);
    // 4) second input NULL
    EXPECT_EQ(qhblas_hvx_hf_vector_dot_ahf(input_arr1, nullptr, &output, ARR_LEN), -1);
    // 5) both inputs NULL
    EXPECT_EQ(qhblas_hvx_hf_vector_dot_ahf(nullptr, nullptr, &output, ARR_LEN), -1);
    // 6) both inputs NULL, length == 0
    EXPECT_EQ(qhblas_hvx_hf_vector_dot_ahf(nullptr, nullptr, &output, 0), -1);
    // 7) both inputs valid, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_hf_vector_dot_ahf(input_arr1, input_arr2, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(HfVectorDotAhfTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_hf_vector_dot_ahf(input_arr1, input_arr2, &output, ARR_LEN), 0);

    // Compare scalar result with reference.
    // NOTE: output is stored as __fp16. 
    // At magnitude ~128, FP16 resolution (ULP) is 0.0625.
    // The quantization error alone can be ~0.03. 
    // We set tolerance to 0.2 to safely cover 1-2 ULPs of error + rounding noise.
    const float tolerance = 2e-1f; 
    
    EXPECT_NEAR(static_cast<float>(output), ref_output, tolerance)
        << "Mismatch in dot‑product result: output=" << static_cast<float>(output) 
        << " ref=" << ref_output;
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
