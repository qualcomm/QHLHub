#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_hf_vector_self_min_ahf.c:
 * ------------------------------------------------------------
 * Original logic tested qhblas_hvx_hf_vector_self_min_ahf with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, full length)
 *   - Typical flow (random ranges for __fp16 values)
 *   - Boundary checks (length == 0)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT16          -> fill_random_range_fp16() helper
 *   - TEST_INVALID_INPUT_A1      -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_SCALAR_QFLOAT16 -> Call function, compare scalar output with reference
 */
#if __HEXAGON_ARCH__ >= 68
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Configuration (fallback if not defined elsewhere)                         */
/* -------------------------------------------------------------------------- */
#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper range definition (mirrors original ranges0)                         */
/* -------------------------------------------------------------------------- */
struct range_fp16_t {
    float lo;
    float hi;
};

static const range_fp16_t ranges0[] = {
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
        const range_fp16_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        float val = r.lo + rnd * (r.hi - r.lo);
        arr[i] = static_cast<__fp16>(val);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation – compute minimum of the input array                */
/* -------------------------------------------------------------------------- */
static float generate_ref_output(const __fp16 *in, uint32_t size) {
    __fp16 min = in[0];
    for (uint32_t i = 0; i < size; ++i) {
        if (min > in[i]) {
            min = in[i];
        }
    }
    return static_cast<float>(min);
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class HfVectorSelfMinAhfTest : public ::testing::Test {
protected:
    __fp16 input_arr[ARR_LEN];
    __fp16 output;   // scalar output from the function under test
    float  ref_min;  // reference minimum value (float)

    void SetUp() override {
        // Populate input array with random values within the defined ranges
        fill_random_range_fp16(input_arr, ARR_LEN);
        // Compute reference result for the full length
        ref_min = generate_ref_output(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries in test_data with expect_res = -1)   */
/* -------------------------------------------------------------------------- */
TEST_F(HfVectorSelfMinAhfTest, InvalidInputs) {
    // 1) length == 0 (valid pointers)
    EXPECT_EQ(qhblas_hvx_hf_vector_self_min_ahf(input_arr, &output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_hf_vector_self_min_ahf(input_arr, nullptr, ARR_LEN), -1);

    // 3) output pointer NULL, length == 0
    EXPECT_EQ(qhblas_hvx_hf_vector_self_min_ahf(input_arr, nullptr, 0), -1);

    // 4) input pointer NULL, valid output
    EXPECT_EQ(qhblas_hvx_hf_vector_self_min_ahf(nullptr, &output, ARR_LEN), -1);

    // 5) input pointer NULL, length == 0
    EXPECT_EQ(qhblas_hvx_hf_vector_self_min_ahf(nullptr, &output, 0), -1);

    // 6) both pointers NULL, length > 0
    EXPECT_EQ(qhblas_hvx_hf_vector_self_min_ahf(nullptr, nullptr, ARR_LEN), -1);

    // 7) both pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_hf_vector_self_min_ahf(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(HfVectorSelfMinAhfTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_hf_vector_self_min_ahf(input_arr, &output, ARR_LEN), 0);

    // Compare scalar output with reference (allowing half‑precision tolerance)
    const float tolerance = 1e-3f;   // reasonable for __fp16
    EXPECT_NEAR(static_cast<float>(output), ref_min, tolerance);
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
