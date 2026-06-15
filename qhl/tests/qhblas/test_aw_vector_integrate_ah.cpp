#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_ah_vector_integrate_aw.c:
 * ------------------------------------------------------------
 * Original logic tested qhblas_hvx_aw_vector_integrate_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid arrays)
 *   - Typical flow (random ranges for int16_t input)
 *   - Boundary checks (cumulative sum verification)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT32          -> fill_random_range_int16() helper
 *   - TEST_INVALID_INPUT_A1    -> Explicit EXPECT_EQ checks for each invalid scenario
 *   - TEST_INPUT_AW             -> Call function, EXPECT_EQ(0), then element‑wise EXPECT_EQ against reference
 *   - generate_ref_output       -> generate_ref_output() helper (cumulative sum)
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <ctime>
#include "qhmath.h"
#include "qhblas_hvx.h"

/* -------------------------------------------------------------------------- */
/* Configuration (mirrors original test environment)                         */
/* -------------------------------------------------------------------------- */
#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Simple range structure (mirrors range_int16_t from qhblas_test.h)          */
/* -------------------------------------------------------------------------- */
struct range_int16_t {
    int16_t lo;
    int16_t hi;
};

/* -------------------------------------------------------------------------- */
/* Test ranges – three intervals covering the full int16_t domain            */
/* -------------------------------------------------------------------------- */
static const range_int16_t ranges0[] = {
    { INT16_MIN, -100 },
    { -100,       100 },
    {  100,  INT16_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper: fill an int16_t array with random values inside the defined ranges */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int16(int16_t *arr, uint32_t len) {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        // rand() yields [0, RAND_MAX]; scale to [lo, hi]
        int32_t range = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        int32_t rnd = std::rand() % (RAND_MAX + 1);
        arr[i] = static_cast<int16_t>(r.lo + (rnd * range) / RAND_MAX);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation – cumulative sum of input_arr                        */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int16_t *input, int32_t *ref, uint32_t len) {
    int32_t sum = 0;
    for (uint32_t i = 0; i < len; ++i) {
        sum += static_cast<int32_t>(input[i]);
        ref[i] = sum;
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – reusable buffers for each test case                        */
/* -------------------------------------------------------------------------- */
class AwVectorIntegrateAHTest : public ::testing::Test {
protected:
    int16_t input_arr[ARR_LEN];
    int32_t output[ARR_LEN];
    int32_t ref_output[ARR_LEN];

    void SetUp() override {
        fill_random_range_int16(input_arr, ARR_LEN);
        generate_ref_output(input_arr, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries in test_data with expect_res = -1)   */
/* -------------------------------------------------------------------------- */
TEST_F(AwVectorIntegrateAHTest, InvalidInputs) {
    // 1) size == 0, valid pointers
    EXPECT_EQ(qhblas_hvx_aw_vector_integrate_ah(input_arr, output, 0), -1);

    // 2) output pointer NULL, size > 0
    EXPECT_EQ(qhblas_hvx_aw_vector_integrate_ah(input_arr, nullptr, ARR_LEN), -1);

    // 3) output pointer NULL, size == 0
    EXPECT_EQ(qhblas_hvx_aw_vector_integrate_ah(input_arr, nullptr, 0), -1);

    // 4) input pointer NULL, size > 0
    EXPECT_EQ(qhblas_hvx_aw_vector_integrate_ah(nullptr, output, ARR_LEN), -1);

    // 5) input pointer NULL, size == 0
    EXPECT_EQ(qhblas_hvx_aw_vector_integrate_ah(nullptr, output, 0), -1);

    // 6) both pointers NULL, size > 0
    EXPECT_EQ(qhblas_hvx_aw_vector_integrate_ah(nullptr, nullptr, ARR_LEN), -1);

    // 7) both pointers NULL, size == 0
    EXPECT_EQ(qhblas_hvx_aw_vector_integrate_ah(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(AwVectorIntegrateAHTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_aw_vector_integrate_ah(input_arr, output, ARR_LEN), 0);

    // Verify each element against the reference output
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone entry point (optional – required if not using external runner)*/
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
