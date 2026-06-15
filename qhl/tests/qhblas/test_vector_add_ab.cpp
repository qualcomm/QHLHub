#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_add_ab.c:
 * ---------------------------------------------------
 * Original logic tested qhblas_hvx_vector_add_ab with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges/equivalence)
 *   - Boundary checks (saturation of int8 addition)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8          -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A2   -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_AH2           -> Valid‑input test with reference generation
 *   - generate_ref_output      -> generate_ref_output() helper (scalar reference)
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include "qhblas_hvx.h"   // Header that declares qhblas_hvx_vector_add_ab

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
static void fill_random_range(int8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        int32_t rnd = rand() % (RAND_MAX + 1);               // [0, RAND_MAX]
        int8_t val = static_cast<int8_t>(r.lo + (rnd * span) / RAND_MAX);
        arr[i] = val;
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int8_t *a,
                                const int8_t *b,
                                int8_t *ref,
                                uint32_t size) {
    for (uint32_t i = 0; i < size; ++i) {
        int16_t sum = static_cast<int16_t>(a[i]) + static_cast<int16_t>(b[i]);
        if (sum > 127)  sum = 127;
        if (sum < -128) sum = -128;
        ref[i] = static_cast<int8_t>(sum);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorAddABTest : public ::testing::Test {
protected:
    int8_t input_arr1[ARR_LEN];
    int8_t input_arr2[ARR_LEN];
    int8_t output[ARR_LEN];
    int8_t ref_output[ARR_LEN];

    void SetUp() override {
        // Seed once per test run
        static bool seeded = false;
        if (!seeded) {
            std::srand(static_cast<unsigned>(std::time(nullptr)));
            seeded = true;
        }

        // Fill inputs with random values respecting the defined ranges
        fill_random_range(input_arr1, ARR_LEN);
        fill_random_range(input_arr2, ARR_LEN);

        // Compute reference output for the whole buffer
        generate_ref_output(input_arr1, input_arr2, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries with expect_res = -1)                 */
/* -------------------------------------------------------------------------- */
TEST_F(VectorAddABTest, InvalidInputs) {
    // 1) length == 0, valid pointers
    EXPECT_EQ(qhblas_hvx_vector_add_ab(input_arr1, input_arr2, output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_vector_add_ab(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 3) length == 0, output NULL
    EXPECT_EQ(qhblas_hvx_vector_add_ab(input_arr1, input_arr2, nullptr, 0), -1);

    // 4) second input NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_add_ab(input_arr1, nullptr, output, ARR_LEN), -1);

    // 5) second input NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_ab(input_arr1, nullptr, output, 0), -1);

    // 6) second input NULL, output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_add_ab(input_arr1, nullptr, nullptr, ARR_LEN), -1);

    // 7) second input NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_ab(input_arr1, nullptr, nullptr, 0), -1);

    // 8) first input NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_add_ab(nullptr, input_arr2, output, ARR_LEN), -1);

    // 9) first input NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_ab(nullptr, input_arr2, output, 0), -1);

    //10) first input NULL, output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_add_ab(nullptr, input_arr2, nullptr, ARR_LEN), -1);

    //11) first input NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_ab(nullptr, input_arr2, nullptr, 0), -1);

    //12) both inputs NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_add_ab(nullptr, nullptr, output, ARR_LEN), -1);

    //13) both inputs NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_ab(nullptr, nullptr, output, 0), -1);

    //14) both inputs NULL, output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_add_ab(nullptr, nullptr, nullptr, ARR_LEN), -1);

    //15) both inputs NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_ab(nullptr, nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorAddABTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_add_ab(input_arr1, input_arr2, output, ARR_LEN), 0);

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
