#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_scaling_aw.c:
 * -------------------------------------------------------
 * Original logic tested qhblas_hvx_vector_scaling_aw with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random integer ranges)
 *   - Boundary checks (saturation of 0x80000000)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT32          -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_SCALE -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_SCALE_INT16   -> Valid‑input test with reference generation and element‑wise EXPECT_EQ
 *   - generate_ref_output       -> generate_ref_output() helper mirroring original scaling logic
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

struct range_int32_t {
    int32_t lo;
    int32_t hi;
};

static const range_int32_t ranges0[] = {
    { -200000, -10000 },
    { -10000,  -1000 },
    { -1000,    1000 },
    {  1000,   10000 },
    { 10000,  200000 }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

static const int32_t scale_factor = static_cast<int32_t>(0.3 * 2147483648.0); // ≈ 0.3 * 2^31

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT32)                             */
/* -------------------------------------------------------------------------- */
static void fill_random_range(int32_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int32_t &r = ranges0[i % RANGE_CNT0];
        // rand() returns [0, RAND_MAX]; scale to [lo, hi]
        int64_t span = static_cast<int64_t>(r.hi) - static_cast<int64_t>(r.lo) + 1;
        int32_t rnd = static_cast<int32_t>(rand() % span);
        arr[i] = r.lo + rnd;
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int32_t *in, int32_t *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        int64_t prod = static_cast<int64_t>(in[i]) * scale_factor + 0x40000000LL;
        int32_t mpy = static_cast<int32_t>(prod >> 31);
        ref[i] = (mpy == static_cast<int32_t>(0x80000000) ? 0x7fffffff : mpy);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorScalingAWTest : public ::testing::Test {
protected:
    int32_t input_arr[ARR_LEN];
    int32_t output_arr[ARR_LEN];
    int32_t ref_output[ARR_LEN];

    void SetUp() override {
        // Seed RNG for reproducibility (optional)
        std::srand(static_cast<unsigned>(std::time(nullptr)));

        // Initialise input with random values in the defined ranges
        fill_random_range(input_arr, ARR_LEN);

        // Compute reference output for the whole buffer
        generate_ref_output(input_arr, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorScalingAWTest, InvalidInputs) {
    // 1) length == 0 (valid pointers)
    EXPECT_EQ(qhblas_hvx_vector_scaling_aw(input_arr, scale_factor, output_arr, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_vector_scaling_aw(input_arr, scale_factor, nullptr, ARR_LEN), -1);

    // 3) output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_scaling_aw(input_arr, scale_factor, nullptr, 0), -1);

    // 4) input pointer NULL
    EXPECT_EQ(qhblas_hvx_vector_scaling_aw(nullptr, scale_factor, output_arr, ARR_LEN), -1);

    // 5) input NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_scaling_aw(nullptr, scale_factor, output_arr, 0), -1);

    // 6) both input and output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_scaling_aw(nullptr, scale_factor, nullptr, ARR_LEN), -1);

    // 7) both input and output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_scaling_aw(nullptr, scale_factor, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorScalingAWTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_scaling_aw(input_arr, scale_factor, output_arr, ARR_LEN), 0);

    // Verify each element against the reference
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output_arr[i], ref_output[i]) << "Mismatch at index " << i;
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
