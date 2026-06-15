#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_i_vector_norm_ah.c:
 * -------------------------------------------------------
 * Original logic tested qhblas_hvx_i_vector_norm_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges across INT16 spectrum)
 *   - Boundary checks (minimum/maximum INT16 values)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16          -> fill_random_range_int16() helper
 *   - TEST_INVALID_INPUT_A1    -> explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_SCALAR_INT16   -> explicit call, EXPECT_EQ for return, and element‑wise comparison
 *   - generate_ref_output       -> generate_ref_output() helper mirroring original computation
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <limits>

extern "C" {
#include "qhblas_hvx.h"
}

/* -------------------------------------------------------------------------- */
/* Configuration (fallback if not defined elsewhere)                         */
/* -------------------------------------------------------------------------- */
#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Range definition – mirrors the original ranges0 array                      */
/* -------------------------------------------------------------------------- */
struct range_int16_t {
    int16_t lo;
    int16_t hi;
};

static const range_int16_t ranges0[] = {
    { std::numeric_limits<int16_t>::min(), static_cast<int16_t>(-10000) },
    { static_cast<int16_t>(-10000), static_cast<int16_t>(-1000) },
    { static_cast<int16_t>(-1000),  static_cast<int16_t>(1000) },
    { static_cast<int16_t>(1000),   static_cast<int16_t>(10000) },
    { static_cast<int16_t>(10000),  std::numeric_limits<int16_t>::max() }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper: fill an int16_t array with pseudo‑random values inside the ranges   */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int16(int16_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        // rand() returns [0, RAND_MAX]; scale to [lo, hi]
        double rnd = static_cast<double>(rand()) / static_cast<double>(RAND_MAX);
        arr[i] = static_cast<int16_t>(r.lo + rnd * (r.hi - r.lo));
    }
}

/* -------------------------------------------------------------------------- */
/* Reference implementation – identical to the original generate_ref_output */
/* -------------------------------------------------------------------------- */
static int64_t generate_ref_output(const int16_t *in, uint32_t size) {
    int64_t acc = 0;
    for (uint32_t i = 0; i < size; ++i) {
        acc += static_cast<int64_t>(in[i]) * static_cast<int64_t>(in[i]);
    }
    acc <<= 1;                                   // multiply by 2
    double out_double = static_cast<double>(acc) /
                        static_cast<double>(0x8000000000000000ULL); // 2^63
    double out_sqrt = std::sqrt(out_double) *
                      static_cast<double>(0x8000000000000000ULL);
    return static_cast<int64_t>(out_sqrt);
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers and reference value                 */
/* -------------------------------------------------------------------------- */
class IVectorNormAHTest : public ::testing::Test {
protected:
    int16_t  input_arr[ARR_LEN];
    int64_t  output;
    int64_t  ref_output;

    void SetUp() override {
        fill_random_range_int16(input_arr, ARR_LEN);
        ref_output = generate_ref_output(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries in test_data with expect_res = -1)   */
/* -------------------------------------------------------------------------- */
TEST_F(IVectorNormAHTest, InvalidInputs) {
    // 1) valid input, valid output pointer, length = 0
    EXPECT_EQ(qhblas_hvx_i_vector_norm_ah(input_arr, &output, 0), -1);

    // 2) valid input, NULL output pointer, non‑zero length
    EXPECT_EQ(qhblas_hvx_i_vector_norm_ah(input_arr, nullptr, ARR_LEN), -1);

    // 3) valid input, NULL output pointer, length = 0
    EXPECT_EQ(qhblas_hvx_i_vector_norm_ah(input_arr, nullptr, 0), -1);

    // 4) NULL input pointer, valid output pointer, non‑zero length
    EXPECT_EQ(qhblas_hvx_i_vector_norm_ah(nullptr, &output, ARR_LEN), -1);

    // 5) NULL input pointer, valid output pointer, length = 0
    EXPECT_EQ(qhblas_hvx_i_vector_norm_ah(nullptr, &output, 0), -1);

    // 6) NULL input pointer, NULL output pointer, non‑zero length
    EXPECT_EQ(qhblas_hvx_i_vector_norm_ah(nullptr, nullptr, ARR_LEN), -1);

    // 7) NULL input pointer, NULL output pointer, length = 0
    EXPECT_EQ(qhblas_hvx_i_vector_norm_ah(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(IVectorNormAHTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_i_vector_norm_ah(input_arr, &output, ARR_LEN), 0);

    // Verify the computed result matches the reference
    EXPECT_EQ(output, ref_output) << "Mismatch between kernel output and reference";
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone main (optional – enables running this file directly)           */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
