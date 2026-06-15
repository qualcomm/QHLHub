#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_sub_ab.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_hvx_vector_sub_ab with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (clamping of subtraction result)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8          -> fill_random_range_int8() helper
 *   - TEST_INVALID_INPUT_A2   -> Explicit loop over test_invalid entries, EXPECT_EQ(..., -1)
 *   - TEST_INPUT_AH2          -> Valid‑input test calling the function and comparing to reference
 *   - generate_ref_output      -> generate_ref_output() helper that mimics scalar reference
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <algorithm>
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
/* Random fill helper (mirrors INIT_INPUT_INT8)                               */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int8(int8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        int32_t rnd = rand() % (RAND_MAX + 1);
        arr[i] = static_cast<int8_t>(r.lo + (rnd * span) / RAND_MAX);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int8_t *in1,
                                const int8_t *in2,
                                int8_t *ref,
                                uint32_t size) {
    for (uint32_t i = 0; i < size; ++i) {
        int16_t diff = static_cast<int16_t>(in1[i]) - static_cast<int16_t>(in2[i]);
        if (diff > 127) diff = 127;
        else if (diff < -127) diff = -128;
        ref[i] = static_cast<int8_t>(diff);
    }
}

/* -------------------------------------------------------------------------- */
/* Test data structures (mirrors test_invalid)                                */
/* -------------------------------------------------------------------------- */
struct test_invalid {
    int8_t *input_arr1;
    int8_t *input_arr2;
    int8_t *output;
    uint32_t length;
    int32_t expect_res;
};

/* Buffers that will be reused across tests */
static int8_t input_arr1_buf[ARR_LEN];
static int8_t input_arr2_buf[ARR_LEN];
static int8_t output_buf[ARR_LEN];
static int8_t ref_output_buf[ARR_LEN];

/* The exhaustive list of invalid‑input scenarios from the original file */
static const test_invalid test_data[] = {
    { input_arr1_buf, input_arr2_buf, output_buf, 0,       -1 },
    { input_arr1_buf, input_arr2_buf, nullptr,   ARR_LEN, -1 },
    { input_arr1_buf, input_arr2_buf, nullptr,   0,       -1 },
    { input_arr1_buf, nullptr,       output_buf, ARR_LEN, -1 },
    { input_arr1_buf, nullptr,       output_buf, 0,       -1 },
    { input_arr1_buf, nullptr,       nullptr,   ARR_LEN, -1 },
    { input_arr1_buf, nullptr,       nullptr,   0,       -1 },
    { nullptr,       input_arr2_buf, output_buf, ARR_LEN, -1 },
    { nullptr,       input_arr2_buf, output_buf, 0,       -1 },
    { nullptr,       input_arr2_buf, nullptr,   ARR_LEN, -1 },
    { nullptr,       input_arr2_buf, nullptr,   0,       -1 },
    { nullptr,       nullptr,       output_buf, ARR_LEN, -1 },
    { nullptr,       nullptr,       output_buf, 0,       -1 },
    { nullptr,       nullptr,       nullptr,   ARR_LEN, -1 },
    { nullptr,       nullptr,       nullptr,   0,       -1 }
};

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers and common setup                     */
/* -------------------------------------------------------------------------- */
class VectorSubABTest : public ::testing::Test {
protected:
    int8_t *in1 = input_arr1_buf;
    int8_t *in2 = input_arr2_buf;
    int8_t *out = output_buf;
    int8_t *ref = ref_output_buf;

    void SetUp() override {
        /* Populate input arrays with random values inside the defined ranges */
        fill_random_range_int8(in1, ARR_LEN);
        fill_random_range_int8(in2, ARR_LEN);
        /* Compute reference output for the whole buffer */
        generate_ref_output(in1, in2, ref, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries with expect_res = -1)                 */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSubABTest, InvalidInputs) {
    for (const auto &ti : test_data) {
        int32_t ret = qhblas_hvx_vector_sub_ab(ti.input_arr1,
                                               ti.input_arr2,
                                               ti.output,
                                               ti.length);
        EXPECT_EQ(ret, ti.expect_res)
            << "Failed for case: input1=" << static_cast<const void*>(ti.input_arr1)
            << " input2=" << static_cast<const void*>(ti.input_arr2)
            << " output=" << static_cast<const void*>(ti.output)
            << " length=" << ti.length;
    }
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSubABTest, ValidInput) {
    /* Execute the function under test */
    int32_t ret = qhblas_hvx_vector_sub_ab(in1, in2, out, ARR_LEN);
    EXPECT_EQ(ret, 0) << "Function should succeed for valid inputs";

    /* Verify each element against the reference */
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(out[i], ref[i])
            << "Mismatch at index " << i
            << " (input1=" << static_cast<int>(in1[i])
            << ", input2=" << static_cast<int>(in2[i]) << ")";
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
