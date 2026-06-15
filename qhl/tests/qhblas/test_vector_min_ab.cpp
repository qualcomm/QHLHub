#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_min_ab.c:
 * ---------------------------------------------------
 * Original logic tested qhblas_hvx_vector_min_ab with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (edge int8_t values)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8          -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A2   -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_AH2          -> Valid‑input test with EXPECT_EQ and element‑wise verification
 *   - generate_ref_output     -> Inline reference computation using scalar min
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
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
/* Random fill helper (mirrors INIT_INPUT_INT8)                              */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int8(int8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        int32_t rnd = rand();                     // 0 .. RAND_MAX
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        arr[i] = static_cast<int8_t>(r.lo + (rnd * span) / RAND_MAX);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorMinABTest : public ::testing::Test {
protected:
    int8_t input_arr1[ARR_LEN];
    int8_t input_arr2[ARR_LEN];
    int8_t output[ARR_LEN];
    int8_t ref_output[ARR_LEN];

    void SetUp() override {
        fill_random_range_int8(input_arr1, ARR_LEN);
        fill_random_range_int8(input_arr2, ARR_LEN);
        // generate reference output (scalar min)
        for (uint32_t i = 0; i < ARR_LEN; ++i) {
            ref_output[i] = (input_arr1[i] < input_arr2[i]) ? input_arr1[i] : input_arr2[i];
        }
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMinABTest, InvalidInputs) {
    // 1) length == 0, valid pointers
    EXPECT_EQ(qhblas_hvx_vector_min_ab(input_arr1, input_arr2, output, 0), -1);

    // 2) output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ab(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 3) length == 0, output NULL
    EXPECT_EQ(qhblas_hvx_vector_min_ab(input_arr1, input_arr2, nullptr, 0), -1);

    // 4) input_arr2 NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ab(input_arr1, nullptr, output, ARR_LEN), -1);

    // 5) input_arr2 NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ab(input_arr1, nullptr, output, 0), -1);

    // 6) input_arr2 NULL, output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ab(input_arr1, nullptr, nullptr, ARR_LEN), -1);

    // 7) input_arr2 NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ab(input_arr1, nullptr, nullptr, 0), -1);

    // 8) input_arr1 NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ab(nullptr, input_arr2, output, ARR_LEN), -1);

    // 9) input_arr1 NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ab(nullptr, input_arr2, output, 0), -1);

    //10) input_arr1 NULL, output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ab(nullptr, input_arr2, nullptr, ARR_LEN), -1);

    //11) input_arr1 NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ab(nullptr, input_arr2, nullptr, 0), -1);

    //12) both inputs NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ab(nullptr, nullptr, output, ARR_LEN), -1);

    //13) both inputs NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ab(nullptr, nullptr, output, 0), -1);

    //14) both inputs NULL, output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_min_ab(nullptr, nullptr, nullptr, ARR_LEN), -1);

    //15) both inputs NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_min_ab(nullptr, nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMinABTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_min_ab(input_arr1, input_arr2, output, ARR_LEN), 0);

    // Verify each element against the reference
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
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
