#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_aw_vector_scaling_ah.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_aw_vector_scaling_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (range extremes for int16_t)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16          -> fill_random_range_int16() helper
 *   - TEST_INVALID_INPUT_SCALE -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_SCALE_INT16   -> Valid‑input test with reference generation and element‑wise EXPECT_EQ
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include "qhmath.h"
#include "qhblas_hvx.h"

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_int16_t {
    int16_t lo;
    int16_t hi;
};

static const range_int16_t ranges0[] = {
    { INT16_MIN, static_cast<int16_t>(-1000) },
    { static_cast<int16_t>(-1000), static_cast<int16_t>(-100) },
    { static_cast<int16_t>(-100),  static_cast<int16_t>(100) },
    { static_cast<int16_t>(100),  static_cast<int16_t>(1000) },
    { static_cast<int16_t>(1000), INT16_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT16)                             */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int16(int16_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        // generate a random value within [lo, hi]
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        int16_t rnd = static_cast<int16_t>(rand() % (span + 1));
        arr[i] = static_cast<int16_t>(r.lo + rnd);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                        */
/* -------------------------------------------------------------------------- */
static const int16_t scale_factor = static_cast<int16_t>(0.3 * 32768); // same as original

static void generate_ref_output(const int16_t *in, int32_t *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        // reference: ((int32_t)in[i] * (int32_t)scale_factor) << 1
        ref[i] = (static_cast<int32_t>(in[i]) * static_cast<int32_t>(scale_factor)) << 1;
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class AwVectorScalingTest : public ::testing::Test {
protected:
    int16_t  input_arr[ARR_LEN];
    int32_t  output[ARR_LEN];
    int32_t  ref_output[ARR_LEN];

    void SetUp() override {
        // Seed RNG for reproducibility if desired
        std::srand(static_cast<unsigned>(std::time(nullptr)));
        fill_random_range_int16(input_arr, ARR_LEN);
        generate_ref_output(input_arr, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(AwVectorScalingTest, InvalidInputs) {
    // 1) length == 0 (valid pointers)
    EXPECT_EQ(qhblas_hvx_aw_vector_scaling_ah(input_arr, scale_factor, output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_aw_vector_scaling_ah(input_arr, scale_factor, nullptr, ARR_LEN), -1);

    // 3) length == 0 and output NULL
    EXPECT_EQ(qhblas_hvx_aw_vector_scaling_ah(input_arr, scale_factor, nullptr, 0), -1);

    // 4) input pointer NULL
    EXPECT_EQ(qhblas_hvx_aw_vector_scaling_ah(nullptr, scale_factor, output, ARR_LEN), -1);

    // 5) input NULL, length == 0
    EXPECT_EQ(qhblas_hvx_aw_vector_scaling_ah(nullptr, scale_factor, output, 0), -1);

    // 6) both input and output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_aw_vector_scaling_ah(nullptr, scale_factor, nullptr, ARR_LEN), -1);

    // 7) both input and output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_aw_vector_scaling_ah(nullptr, scale_factor, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(AwVectorScalingTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_aw_vector_scaling_ah(input_arr, scale_factor, output, ARR_LEN), 0);

    // Verify each element against the reference
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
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
