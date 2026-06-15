#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_ah_vector_add_ab.c:
 * -------------------------------------------------------
 * Original logic tested qhblas_hvx_ah_vector_add_ab with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges/equivalence)
 *   - Boundary checks (edge of int8 range)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8          -> fill_random_int8() helper
 *   - TEST_INVALID_INPUT_A2   -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_AH2          -> Valid‑input test with reference generation
 *   - generate_ref_output      -> generate_ref_output() helper (scalar sum)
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
/* Random fill helper (mirrors INIT_INPUT_INT8)                              */
/* -------------------------------------------------------------------------- */
static void fill_random_int8(int8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo) + 1;
        int32_t rnd = std::rand() % span;               // [0, span)
        arr[i] = static_cast<int8_t>(r.lo + rnd);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                        */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int8_t *a1,
                                const int8_t *a2,
                                int16_t *ref,
                                uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = static_cast<int16_t>(a1[i]) + static_cast<int16_t>(a2[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class AhVectorAddABTest : public ::testing::Test {
protected:
    int8_t  input_arr1[ARR_LEN];
    int8_t  input_arr2[ARR_LEN];
    int16_t output[ARR_LEN];
    int16_t ref_output[ARR_LEN];

    void SetUp() override {
        std::srand(static_cast<unsigned>(std::time(nullptr)));
        fill_random_int8(input_arr1, ARR_LEN);
        fill_random_int8(input_arr2, ARR_LEN);
        generate_ref_output(input_arr1, input_arr2, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries with expect_res = -1)                 */
/* -------------------------------------------------------------------------- */
TEST_F(AhVectorAddABTest, InvalidInputs) {
    // 1) length == 0, valid pointers
    EXPECT_EQ(qhblas_hvx_ah_vector_add_ab(input_arr1, input_arr2, output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_ah_vector_add_ab(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 3) first input pointer NULL
    EXPECT_EQ(qhblas_hvx_ah_vector_add_ab(nullptr, input_arr2, output, ARR_LEN), -1);

    // 4) second input pointer NULL
    EXPECT_EQ(qhblas_hvx_ah_vector_add_ab(input_arr1, nullptr, output, ARR_LEN), -1);

    // 5) both input pointers NULL, length > 0
    EXPECT_EQ(qhblas_hvx_ah_vector_add_ab(nullptr, nullptr, output, ARR_LEN), -1);

    // 6) both input pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_ah_vector_add_ab(nullptr, nullptr, nullptr, 0), -1);

    // 7) output NULL with zero length (still invalid per original test)
    EXPECT_EQ(qhblas_hvx_ah_vector_add_ab(input_arr1, input_arr2, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(AhVectorAddABTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_ah_vector_add_ab(input_arr1, input_arr2, output, ARR_LEN), 0);

    // Verify each element against the reference (exact integer match)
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
