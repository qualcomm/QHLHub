#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_max_ah.c:
 * ---------------------------------------------------
 * Original logic tested qhblas_hvx_vector_max_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (int16 min/max ranges)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16          -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A2    -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_AH2            -> Explicit call, EXPECT_EQ(0) and element‑wise EXPECT_EQ against reference
 *   - generate_ref_output       -> generate_ref_output() helper using scalar max logic
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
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
    { INT16_MIN, -100 },
    { -100,      100 },
    {  100,  INT16_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT16)                             */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int16(int16_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        int32_t rnd = static_cast<int32_t>(rand()) % (span + 1);
        arr[i] = static_cast<int16_t>(r.lo + rnd);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int16_t *a1,
                                const int16_t *a2,
                                int16_t *ref,
                                uint32_t size) {
    for (uint32_t i = 0; i < size; ++i) {
        ref[i] = (a1[i] > a2[i]) ? a1[i] : a2[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorMaxAHTest : public ::testing::Test {
protected:
    int16_t input_arr1[ARR_LEN];
    int16_t input_arr2[ARR_LEN];
    int16_t output[ARR_LEN];
    int16_t ref_output[ARR_LEN];

    void SetUp() override {
        // Seed once for reproducibility (optional)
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
/* Invalid‑input tests (mirrors entries with expect_res = -1)                 */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMaxAHTest, InvalidInputs) {
    // 1) output NULL, size valid
    EXPECT_EQ(qhblas_hvx_vector_max_ah(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 2) size == 0 (both pointers valid)
    EXPECT_EQ(qhblas_hvx_vector_max_ah(input_arr1, input_arr2, output, 0), -1);

    // 3) input_arr1 NULL
    EXPECT_EQ(qhblas_hvx_vector_max_ah(nullptr, input_arr2, output, ARR_LEN), -1);

    // 4) input_arr2 NULL
    EXPECT_EQ(qhblas_hvx_vector_max_ah(input_arr1, nullptr, output, ARR_LEN), -1);

    // 5) both inputs NULL
    EXPECT_EQ(qhblas_hvx_vector_max_ah(nullptr, nullptr, output, ARR_LEN), -1);

    // 6) both inputs NULL, size 0
    EXPECT_EQ(qhblas_hvx_vector_max_ah(nullptr, nullptr, output, 0), -1);

    // 7) both inputs NULL, output NULL, size > 0
    EXPECT_EQ(qhblas_hvx_vector_max_ah(nullptr, nullptr, nullptr, ARR_LEN), -1);

    // 8) both inputs NULL, output NULL, size 0
    EXPECT_EQ(qhblas_hvx_vector_max_ah(nullptr, nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMaxAHTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_max_ah(input_arr1, input_arr2, output, ARR_LEN), 0);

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
