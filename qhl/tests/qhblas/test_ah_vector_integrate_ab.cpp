#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_ab_vector_integrate_ah.c:
 * ------------------------------------------------------------
 * Original logic tested qhblas_hvx_ah_vector_integrate_ab with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (cumulative‑sum edge conditions)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8          -> fill_random_int8() helper
 *   - TEST_INVALID_INPUT_A1   -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_AH            -> Valid‑input test with EXPECT_EQ and element‑wise verification
 *   - generate_ref_output      -> generate_ref_output() helper (scalar cumulative sum)
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Configuration (mirrors original test environment)                         */
/* -------------------------------------------------------------------------- */
#ifndef ARR_LEN
#define ARR_LEN 1024          // default length if not supplied by build system
#endif

/* -------------------------------------------------------------------------- */
/* Helper range definition (matches legacy range_int8_t)                     */
/* -------------------------------------------------------------------------- */
struct range_int8_t {
    int8_t lo;
    int8_t hi;
};

/* -------------------------------------------------------------------------- */
/* Test ranges – three intervals covering the full int8 range                */
/* -------------------------------------------------------------------------- */
static const range_int8_t ranges0[] = {
    { INT8_MIN, -100 },
    { -100,      100 },
    {  100,  INT8_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (replaces INIT_INPUT_INT8)                             */
/* -------------------------------------------------------------------------- */
static void fill_random_int8(int8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        int32_t rnd = rand() % (RAND_MAX + 1);               // 0 .. RAND_MAX
        arr[i] = static_cast<int8_t>(r.lo + (rnd * span) / RAND_MAX);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                        */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int8_t *in, int16_t *ref, uint32_t len) {
    int16_t sum = 0;
    for (uint32_t i = 0; i < len; ++i) {
        sum += static_cast<int16_t>(in[i]);
        ref[i] = sum;
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class AhVectorIntegrateABTest : public ::testing::Test {
protected:
    int8_t  input_arr[ARR_LEN];
    int16_t output[ARR_LEN];
    int16_t ref_output[ARR_LEN];

    void SetUp() override {
        /* Populate input with deterministic random data */
        fill_random_int8(input_arr, ARR_LEN);
        /* Compute reference cumulative sum */
        generate_ref_output(input_arr, ref_output, ARR_LEN);
        /* Clear output buffer – not strictly required but mirrors typical init */
        std::memset(output, 0, sizeof(output));
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries in test_data with expect_res = -1)   */
/* -------------------------------------------------------------------------- */
TEST_F(AhVectorIntegrateABTest, InvalidInputs) {
    // 1) valid input, valid output, length == 0
    EXPECT_EQ(qhblas_hvx_ah_vector_integrate_ab(input_arr, output, 0), -1);

    // 2) valid input, NULL output
    EXPECT_EQ(qhblas_hvx_ah_vector_integrate_ab(input_arr, nullptr, ARR_LEN), -1);

    // 3) valid input, NULL output, length == 0
    EXPECT_EQ(qhblas_hvx_ah_vector_integrate_ab(input_arr, nullptr, 0), -1);

    // 4) NULL input, valid output
    EXPECT_EQ(qhblas_hvx_ah_vector_integrate_ab(nullptr, output, ARR_LEN), -1);

    // 5) NULL input, valid output, length == 0
    EXPECT_EQ(qhblas_hvx_ah_vector_integrate_ab(nullptr, output, 0), -1);

    // 6) NULL input, NULL output, length > 0
    EXPECT_EQ(qhblas_hvx_ah_vector_integrate_ab(nullptr, nullptr, ARR_LEN), -1);

    // 7) NULL input, NULL output, length == 0
    EXPECT_EQ(qhblas_hvx_ah_vector_integrate_ab(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful case)                            */
/* -------------------------------------------------------------------------- */
TEST_F(AhVectorIntegrateABTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_ah_vector_integrate_ab(input_arr, output, ARR_LEN), 0);

    // Verify each element against the reference output
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone test runner (optional – required when compiled directly)      */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
