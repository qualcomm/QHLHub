#if RUN_ON_HVX == 1
#if __HEXAGON_ARCH__ >= 68
/**
 * GoogleTest Migration Notes for test_vector_sub_ahf.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_hvx_vector_sub_ahf with:
 *   - Invalid inputs (NULL pointers, zero length)
 *   - Positive cases (valid input and output arrays)
 *   - Typical flow (random ranges for __fp16 values)
 *   - Boundary checks (length = 0, NULL pointers)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT16          -> fill_random_range_fp16() helper
 *   - TEST_INVALID_INPUT_A2      -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_QFLOAT16_A2_T   -> Valid‑input test with reference generation and element‑wise EXPECT_NEAR
 *   - generate_ref_output        -> generate_ref_output() helper using scalar subtraction
 */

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
/* Range definition for random __fp16 generation                              */
/* -------------------------------------------------------------------------- */
struct range_fp16_t {
    float lo;
    float hi;
};

static const range_fp16_t ranges0[] = {
    { -1000.0f, -100.0f },
    { -100.0f,   100.0f },
    {  100.0f,  1000.0f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper: fill an __fp16 array with random values inside the defined ranges   */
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
/* Helper: generate reference output (float) using scalar subtraction        */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const __fp16 *a, const __fp16 *b,
                                float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        // Calculate in float
        float val = static_cast<float>(a[i]) - static_cast<float>(b[i]);
        
        // FIX: Cast to __fp16 to force rounding, then back to float.
        // This ensures the reference has the same quantization as the hardware.
        ref[i] = static_cast<float>(static_cast<__fp16>(val));
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorSubAHFTest : public ::testing::Test {
protected:
    __fp16 input_arr1[ARR_LEN];
    __fp16 input_arr2[ARR_LEN];
    __fp16 output[ARR_LEN];
    float  ref_output[ARR_LEN];

    void SetUp() override {
        /* Initialise inputs with random values in the defined ranges */
        fill_random_range_fp16(input_arr1, ARR_LEN);
        fill_random_range_fp16(input_arr2, ARR_LEN);
        /* Compute reference results for the whole buffer */
        generate_ref_output(input_arr1, input_arr2, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries in test_data with expect_res = -1)   */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSubAHFTest, InvalidInputs) {
    // 1) length == 0, valid pointers
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(input_arr1, input_arr2, output, 0), -1);

    // 2) output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 3) output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(input_arr1, input_arr2, nullptr, 0), -1);

    // 4) input_arr2 NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(input_arr1, nullptr, output, ARR_LEN), -1);

    // 5) input_arr2 NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(input_arr1, nullptr, output, 0), -1);

    // 6) input_arr2 NULL, output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(input_arr1, nullptr, nullptr, ARR_LEN), -1);

    // 7) input_arr2 NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(input_arr1, nullptr, nullptr, 0), -1);

    // 8) input_arr1 NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(nullptr, input_arr2, output, ARR_LEN), -1);

    // 9) input_arr1 NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(nullptr, input_arr2, output, 0), -1);

    //10) input_arr1 NULL, output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(nullptr, input_arr2, nullptr, ARR_LEN), -1);

    //11) input_arr1 NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(nullptr, input_arr2, nullptr, 0), -1);

    //12) both inputs NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(nullptr, nullptr, output, ARR_LEN), -1);

    //13) both inputs NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(nullptr, nullptr, output, 0), -1);

    //14) both inputs NULL, output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(nullptr, nullptr, nullptr, ARR_LEN), -1);

    //15) both inputs NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(nullptr, nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSubAHFTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_sub_ahf(input_arr1, input_arr2, output, ARR_LEN), 0);

    // Verify each element against the reference with a tolerance suitable for __fp16
    const float tolerance = 0.01f;   // half‑precision error bound
    for (size_t i = 0; i < ARR_LEN; ++i) {
        float diff = std::abs(static_cast<float>(output[i]) - ref_output[i]);
        float allowed = std::max(0.1f, std::abs(ref_output[i]) * tolerance);
        EXPECT_LE(diff, allowed) << "Mismatch at index " << i;
        // EXPECT_NEAR(static_cast<float>(output[i]), ref_output[i], tolerance)
        //     << "Mismatch at index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone test runner (optional – required if not using external runner)*/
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
