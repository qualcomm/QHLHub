#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_add_aw.c:
 * ---------------------------------------------------
 * Original logic tested qhblas_hvx_vector_add_aw with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (saturation to INT32 limits)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT32          -> fill_random_range_int32() helper
 *   - TEST_INVALID_INPUT_A2    -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_AH2           -> Valid‑input test with reference generation and element‑wise checks
 *   - generate_ref_output       -> generate_ref_output() helper (scalar reference)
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
    { -200000, -10000  },
    { -10000,  -1000   },
    { -1000,    1000   },
    {  1000,    10000  },
    {  10000,   200000 }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT32)                             */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int32(int32_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int32_t &r = ranges0[i % RANGE_CNT0];
        // generate a random value in [lo, hi]
        int64_t span = static_cast<int64_t>(r.hi) - static_cast<int64_t>(r.lo) + 1;
        int64_t rnd = static_cast<int64_t>(rand()) % span;
        arr[i] = static_cast<int32_t>(r.lo + rnd);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int32_t *in1,
                                const int32_t *in2,
                                int32_t *ref,
                                uint32_t size) {
    for (uint32_t i = 0; i < size; ++i) {
        int64_t sum = static_cast<int64_t>(in1[i]) + static_cast<int64_t>(in2[i]);
        if (sum > 2147483647LL) sum = 2147483647LL;
        if (sum < -2147483648LL) sum = -2147483648LL;
        ref[i] = static_cast<int32_t>(sum);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorAddAWTest : public ::testing::Test {
protected:
    int32_t input_arr1[ARR_LEN];
    int32_t input_arr2[ARR_LEN];
    int32_t output[ARR_LEN];
    int32_t ref_output[ARR_LEN];

    void SetUp() override {
        // Seed RNG once per test run
        static bool seeded = false;
        if (!seeded) {
            std::srand(static_cast<unsigned>(std::time(nullptr)));
            seeded = true;
        }

        fill_random_range_int32(input_arr1, ARR_LEN);
        fill_random_range_int32(input_arr2, ARR_LEN);
        generate_ref_output(input_arr1, input_arr2, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries with expect_res = -1)                 */
/* -------------------------------------------------------------------------- */
TEST_F(VectorAddAWTest, InvalidInputs) {
    // 1) length == 0, valid pointers
    EXPECT_EQ(qhblas_hvx_vector_add_aw(input_arr1, input_arr2, output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_vector_add_aw(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 3) input_arr2 pointer NULL
    EXPECT_EQ(qhblas_hvx_vector_add_aw(input_arr1, nullptr, output, ARR_LEN), -1);

    // 4) input_arr1 pointer NULL
    EXPECT_EQ(qhblas_hvx_vector_add_aw(nullptr, input_arr2, output, ARR_LEN), -1);

    // 5) both input pointers NULL
    EXPECT_EQ(qhblas_hvx_vector_add_aw(nullptr, nullptr, output, ARR_LEN), -1);

    // 6) both input pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_aw(nullptr, nullptr, nullptr, 0), -1);

    // 7) input_arr1 valid, input_arr2 NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_aw(input_arr1, nullptr, output, 0), -1);

    // 8) input_arr1 NULL, input_arr2 valid, length == 0
    EXPECT_EQ(qhblas_hvx_vector_add_aw(nullptr, input_arr2, output, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorAddAWTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_add_aw(input_arr1, input_arr2, output, ARR_LEN), 0);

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
