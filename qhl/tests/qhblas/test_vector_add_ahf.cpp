#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_add_ahf.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_hvx_vector_add_ahf with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (length == ARR_LEN)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT16          -> fill_random_range_fp16() helper
 *   - TEST_INVALID_INPUT_A2      -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_QFLOAT16_A2_T   -> Valid‑input test with EXPECT_EQ and element‑wise EXPECT_NEAR
 *   - generate_ref_output        -> generate_ref_output() helper (scalar reference)
 */

 #if __HEXAGON_ARCH__ >= 68
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Configuration (mirrors original test environment)                         */
/* -------------------------------------------------------------------------- */
#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures for random range generation                             */
/* -------------------------------------------------------------------------- */
struct range_t {
    float lo;
    float hi;
};

static const range_t ranges0[] = {
    { -1000.0f, -100.0f },
    { -100.0f,   100.0f },
    {  100.0f,  1000.0f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper for __fp16 arrays (mirrors INIT_INPUT_FLOAT16)          */
/* -------------------------------------------------------------------------- */
static void fill_random_range_fp16(__fp16 *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        float val = r.lo + rnd * (r.hi - r.lo);
        arr[i] = static_cast<__fp16>(val);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(uint32_t size,
                                const __fp16 *in1,
                                const __fp16 *in2,
                                float *ref) {
    for (uint32_t i = 0; i < size; ++i) {
        ref[i] = static_cast<float>(in1[i]) + static_cast<float>(in2[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorAddAHFTest : public ::testing::Test {
protected:
    __fp16 input_arr1[ARR_LEN];
    __fp16 input_arr2[ARR_LEN];
    __fp16 output[ARR_LEN];
    float  ref_output[ARR_LEN];

    void SetUp() override {
        /* Initialise inputs with random values inside the defined ranges */
        fill_random_range_fp16(input_arr1, ARR_LEN);
        fill_random_range_fp16(input_arr2, ARR_LEN);

        /* Compute reference output using scalar addition */
        generate_ref_output(ARR_LEN, input_arr1, input_arr2, ref_output);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries in test_data with expect_res = -1)   */
/* -------------------------------------------------------------------------- */
TEST_F(VectorAddAHFTest, InvalidInputs) {
    // 1) output pointer NULL
    EXPECT_EQ(qhblas_hvx_vector_add_ahf(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 2) length == 0 (valid pointers)
    EXPECT_EQ(qhblas_hvx_vector_add_ahf(input_arr1, input_arr2, output, 0), -1);

    // 3) first input NULL
    EXPECT_EQ(qhblas_hvx_vector_add_ahf(nullptr, input_arr2, output, ARR_LEN), -1);

    // 4) second input NULL
    EXPECT_EQ(qhblas_hvx_vector_add_ahf(input_arr1, nullptr, output, ARR_LEN), -1);

    // 5) both inputs NULL
    EXPECT_EQ(qhblas_hvx_vector_add_ahf(nullptr, nullptr, output, ARR_LEN), -1);

    // 6) both inputs NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_ahf(nullptr, nullptr, output, 0), -1);

    // 7) both inputs valid, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_ahf(input_arr1, input_arr2, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorAddAHFTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_add_ahf(input_arr1, input_arr2, output, ARR_LEN), 0);

    // Verify each element against the reference with a tolerance suitable for fp16
    const float tolerance = 0.5f;   // half‑precision error bound
    for (size_t i = 0; i < ARR_LEN; ++i) {
        float out_val = static_cast<float>(output[i]);
         float ref_val_rounded = static_cast<float>(static_cast<__fp16>(ref_output[i]));
        EXPECT_NEAR(out_val, ref_val_rounded, tolerance)
            << "Mismatch at index " << i
            << " (ref=" << ref_val_rounded << ", out=" << out_val << ")";
    }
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
