#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_ah_vector_scaling_ab.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_ah_vector_scaling_ab with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (length == 0)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8            -> fill_random_int8() helper in SetUp()
 *   - TEST_INVALID_INPUT_SCALE   -> explicit EXPECT_EQ checks in InvalidInputs test
 *   - TEST_INPUT_SCALE_INT16     -> generate_ref_output() helper + element‑wise EXPECT_EQ
 *   - Ranges / test_data structs  -> reproduced as static const data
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

struct range_int8_t {
    int8_t lo;
    int8_t hi;
};

static const range_int8_t ranges0[] = {
    { INT8_MIN, static_cast<int8_t>(-50) },
    { static_cast<int8_t>(-50), static_cast<int8_t>(50) },
    { static_cast<int8_t>(50), INT8_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors TEST_INPUT_SCALE_INT16)                     */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int8_t *in,
                                int8_t scaling_factor,
                                int16_t *ref,
                                uint32_t size) {
    for (uint32_t i = 0; i < size; ++i) {
        // ((int16_t)in[i] * (int16_t)scaling_factor) << 1
        ref[i] = static_cast<int16_t>(static_cast<int16_t>(in[i]) *
                                      static_cast<int16_t>(scaling_factor)) << 1;
    }
}

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT8)                              */
/* -------------------------------------------------------------------------- */
static void fill_random_int8(int8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        // generate random value in [lo, hi] inclusive
        int range = static_cast<int>(r.hi) - static_cast<int>(r.lo) + 1;
        int rnd = std::rand() % range;               // [0, range-1]
        arr[i] = static_cast<int8_t>(r.lo + rnd);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class AhVectorScalingABTest : public ::testing::Test {
protected:
    int8_t  input_arr[ARR_LEN];
    int16_t output[ARR_LEN];
    int16_t ref_output[ARR_LEN];
    const int8_t scaling_factor = static_cast<int8_t>(0.3 * 128); // same as legacy

    void SetUp() override {
        std::srand(static_cast<unsigned>(std::time(nullptr)));
        fill_random_int8(input_arr, ARR_LEN);
        generate_ref_output(input_arr, scaling_factor, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(AhVectorScalingABTest, InvalidInputs) {
    // 1) length == 0, valid pointers
    EXPECT_EQ(qhblas_hvx_ah_vector_scaling_ab(input_arr, scaling_factor,
                                             output, 0), -1);

    // 2) output == NULL, length > 0
    EXPECT_EQ(qhblas_hvx_ah_vector_scaling_ab(input_arr, scaling_factor,
                                             nullptr, ARR_LEN), -1);

    // 3) output == NULL, length == 0
    EXPECT_EQ(qhblas_hvx_ah_vector_scaling_ab(input_arr, scaling_factor,
                                             nullptr, 0), -1);

    // 4) input == NULL, length > 0
    EXPECT_EQ(qhblas_hvx_ah_vector_scaling_ab(nullptr, scaling_factor,
                                             output, ARR_LEN), -1);

    // 5) input == NULL, length == 0
    EXPECT_EQ(qhblas_hvx_ah_vector_scaling_ab(nullptr, scaling_factor,
                                             output, 0), -1);

    // 6) both pointers NULL, length > 0
    EXPECT_EQ(qhblas_hvx_ah_vector_scaling_ab(nullptr, scaling_factor,
                                             nullptr, ARR_LEN), -1);

    // 7) both pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_ah_vector_scaling_ab(nullptr, scaling_factor,
                                             nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(AhVectorScalingABTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_ah_vector_scaling_ab(input_arr, scaling_factor,
                                             output, ARR_LEN), 0);

    // Verify each element against the reference (exact integer comparison)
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
