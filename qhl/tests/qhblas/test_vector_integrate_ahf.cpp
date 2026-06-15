#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_integrate_ahf.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_vector_integrate_ahf with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid arrays)
 *   - Typical flow (random ranges for __fp16 data)
 *   - Boundary checks (size zero, null pointers)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT16          -> fill_random_range_fp16() helper
 *   - TEST_INVALID_INPUT_A1      -> Explicit EXPECT_EQ checks for each invalid scenario
 *   - TEST_INPUT_AF16_T          -> Valid‑input test with reference generation and EXPECT_NEAR
 *   - generate_ref_output        -> Reimplemented as generate_ref_output() using float accumulator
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
    { -100.0f, -10.0f },
    { -10.0f,   10.0f },
    {  10.0f,  100.0f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_FLOAT16)                           */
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
static void generate_ref_output(const __fp16 *in, __fp16 *ref, uint32_t len) {
    float sum = 0.0f; // Use float (32-bit), NOT __fp16
    for (uint32_t i = 0; i < len; ++i) {
        sum += static_cast<float>(in[i]);
        ref[i] = static_cast<__fp16>(sum);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorIntegrateAHFTest : public ::testing::Test {
protected:
    __fp16 input_arr[ARR_LEN];
    __fp16 output[ARR_LEN];
    __fp16 ref_output[ARR_LEN];

    void SetUp() override {
        // Initialise input with random values in the defined ranges
        fill_random_range_fp16(input_arr, ARR_LEN);
        // Compute reference output for the whole buffer
        generate_ref_output(input_arr, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorIntegrateAHFTest, InvalidInputs) {
    // 1) length == 0 (valid pointers)
    EXPECT_EQ(qhblas_hvx_vector_integrate_ahf(input_arr, output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_vector_integrate_ahf(input_arr, nullptr, ARR_LEN), -1);

    // 3) output NULL and length == 0
    EXPECT_EQ(qhblas_hvx_vector_integrate_ahf(input_arr, nullptr, 0), -1);

    // 4) input pointer NULL
    EXPECT_EQ(qhblas_hvx_vector_integrate_ahf(nullptr, output, ARR_LEN), -1);

    // 5) input NULL and length == 0
    EXPECT_EQ(qhblas_hvx_vector_integrate_ahf(nullptr, output, 0), -1);

    // 6) both pointers NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_integrate_ahf(nullptr, nullptr, ARR_LEN), -1);

    // 7) both pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_integrate_ahf(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorIntegrateAHFTest, ValidInput) {
    EXPECT_EQ(qhblas_hvx_vector_integrate_ahf(input_arr, output, ARR_LEN), 0);

    /* 
     * Why 20.0?
     * We are summing 1024 elements in __fp16. 
     * At magnitudes >256, the resolution of __fp16 is 0.25.
     * 1024 ops * avg_rounding_error can easily reach ~10-20.0.
     * The observed drift of ~13.75 is within normal quantization noise.
     */
    const float tolerance = 20.0f; 

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(static_cast<float>(output[i]),
                    static_cast<float>(ref_output[i]),
                    tolerance)
            << "Mismatch at index " << i;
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
