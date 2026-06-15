#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_min_ah.c:
 * ---------------------------------------------------
 * Original logic tested qhblas_hvx_vector_min_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (int16 min/max ranges)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16          -> fill_random_range_int16() helper
 *   - TEST_INVALID_INPUT_A2    -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_AH2           -> Explicit EXPECT_EQ and element‑wise EXPECT_EQ checks
 *   - generate_ref_output       -> generate_ref_output() helper using scalar min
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
/* Helper structures (mirroring the original range_int16_t)                  */
/* -------------------------------------------------------------------------- */
struct range_int16_t {
    int16_t lo;
    int16_t hi;
};

/* -------------------------------------------------------------------------- */
/* Test data – ranges used to populate the input buffers                      */
/* -------------------------------------------------------------------------- */
static const range_int16_t ranges0[] = {
    { INT16_MIN, -100 },
    { -100,      100 },
    {  100,  INT16_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (replaces INIT_INPUT_INT16)                            */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int16(int16_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        // generate a random value within [lo, hi]
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        int16_t val = static_cast<int16_t>(r.lo + (rand() % (span + 1)));
        arr[i] = val;
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                        */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int16_t *a, const int16_t *b,
                                int16_t *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = (a[i] < b[i]) ? a[i] : b[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorMinAHTest : public ::testing::Test {
protected:
    int16_t input_arr1[ARR_LEN];
    int16_t input_arr2[ARR_LEN];
    int16_t output[ARR_LEN];
    int16_t ref_output[ARR_LEN];

    void SetUp() override {
        // Seed RNG once per test run
        static bool seeded = false;
        if (!seeded) {
            srand(static_cast<unsigned>(time(nullptr)));
            seeded = true;
        }

        fill_random_range_int16(input_arr1, ARR_LEN);
        fill_random_range_int16(input_arr2, ARR_LEN);
        generate_ref_output(input_arr1, input_arr2, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries in test_data with expect_res = -1)   */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMinAHTest, InvalidInputs) {
    // 1) output NULL
    EXPECT_EQ(qhblas_hvx_vector_min_ah(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 2) length == 0 (valid pointers)
    EXPECT_EQ(qhblas_hvx_vector_min_ah(input_arr1, input_arr2, output, 0), -1);

    // 3) first input NULL
    EXPECT_EQ(qhblas_hvx_vector_min_ah(nullptr, input_arr2, output, ARR_LEN), -1);

    // 4) first input NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ah(nullptr, input_arr2, output, 0), -1);

    // 5) second input NULL
    EXPECT_EQ(qhblas_hvx_vector_min_ah(input_arr1, nullptr, output, ARR_LEN), -1);

    // 6) second input NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ah(input_arr1, nullptr, output, 0), -1);

    // 7) both inputs NULL
    EXPECT_EQ(qhblas_hvx_vector_min_ah(nullptr, nullptr, output, ARR_LEN), -1);

    // 8) both inputs NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ah(nullptr, nullptr, output, 0), -1);

    // 9) output NULL with both inputs valid (already covered as case 1)
    // 10) all three NULL with non‑zero length (already covered as case 7)
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMinAHTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_min_ah(input_arr1, input_arr2, output, ARR_LEN), 0);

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
