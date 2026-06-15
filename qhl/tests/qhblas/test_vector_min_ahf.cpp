#if RUN_ON_HVX == 1
#if __HEXAGON_ARCH__ >= 68
/**
 * GoogleTest Migration Notes for test_vector_min_ahf.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_hvx_vector_min_ahf with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (array length extremes)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT16          -> fill_random_range_fp16()
 *   - TEST_INVALID_INPUT_A2      -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_QFLOAT16_A2_T   -> Valid‑input test with reference generation and element‑wise EXPECT_NEAR
 *   - generate_ref_output        -> generate_ref_output() helper using scalar min logic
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
/* Helper structures for random range generation                             */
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
static void generate_ref_output(const __fp16 *a1,
                                const __fp16 *a2,
                                float *ref,
                                uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        // scalar reference uses float promotion
        ref[i] = (static_cast<float>(a1[i]) < static_cast<float>(a2[i]))
                 ? static_cast<float>(a1[i])
                 : static_cast<float>(a2[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – reusable buffers                                            */
/* -------------------------------------------------------------------------- */
class VectorMinAHFTest : public ::testing::Test {
protected:
    __fp16 input_arr1[ARR_LEN];
    __fp16 input_arr2[ARR_LEN];
    __fp16 output[ARR_LEN];
    float  ref_output[ARR_LEN];

    void SetUp() override {
        // Populate inputs with random values inside the defined ranges
        fill_random_range_fp16(input_arr1, ARR_LEN);
        fill_random_range_fp16(input_arr2, ARR_LEN);
        // Compute reference results for the whole buffer
        generate_ref_output(input_arr1, input_arr2, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries with expect_res = -1)                */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMinAHFTest, InvalidInputs) {
    // 1) length == 0, valid pointers
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(input_arr1, input_arr2, output, 0), -1);

    // 2) output == nullptr, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 3) output == nullptr, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(input_arr1, input_arr2, nullptr, 0), -1);

    // 4) input_arr2 == nullptr, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(input_arr1, nullptr, output, ARR_LEN), -1);

    // 5) input_arr2 == nullptr, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(input_arr1, nullptr, output, 0), -1);

    // 6) input_arr2 == nullptr, output == nullptr, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(input_arr1, nullptr, nullptr, ARR_LEN), -1);

    // 7) input_arr2 == nullptr, output == nullptr, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(input_arr1, nullptr, nullptr, 0), -1);

    // 8) input_arr1 == nullptr, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(nullptr, input_arr2, output, ARR_LEN), -1);

    // 9) input_arr1 == nullptr, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(nullptr, input_arr2, output, 0), -1);

    //10) input_arr1 == nullptr, output == nullptr, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(nullptr, input_arr2, nullptr, ARR_LEN), -1);

    //11) input_arr1 == nullptr, output == nullptr, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(nullptr, input_arr2, nullptr, 0), -1);

    //12) both inputs nullptr, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(nullptr, nullptr, output, ARR_LEN), -1);

    //13) both inputs nullptr, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(nullptr, nullptr, output, 0), -1);

    //14) both inputs nullptr, output nullptr, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(nullptr, nullptr, nullptr, ARR_LEN), -1);

    //15) both inputs nullptr, output nullptr, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(nullptr, nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMinAHFTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_min_ahf(input_arr1, input_arr2, output, ARR_LEN), 0);

    // Verify each element against the reference with a tolerance suitable for fp16
    const float tolerance = 1e-3f;   // fp16 precision limit
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(static_cast<float>(output[i]), ref_output[i], tolerance)
            << "Mismatch at index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone test runner (optional)                                         */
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
