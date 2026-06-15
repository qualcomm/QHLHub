#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_integrate_aw.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_vector_integrate_aw with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (int32 min/max ranges)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT32          -> fill_random_range_int32() helper
 *   - TEST_INVALID_INPUT_A1    -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_AW            -> Call function, check return, compare element‑wise
 *   - generate_ref_output      -> Same helper retained (cumulative sum)
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include "qhblas_hvx.h"   // function under test
#include "qhmath.h"       // for INT32_MIN / INT32_MAX if needed

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures                                                          */
/* -------------------------------------------------------------------------- */
struct range_int32_t {
    int32_t lo;
    int32_t hi;
};

/* -------------------------------------------------------------------------- */
/* Test data – ranges for random generation                                   */
/* -------------------------------------------------------------------------- */
static const range_int32_t ranges0[] = {
    { INT32_MIN, -100 },
    { -100,       100 },
    {  100,  INT32_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT32)                              */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int32(int32_t *arr, uint32_t len) {
    std::srand(static_cast<unsigned>(std::time(nullptr)));
    for (uint32_t i = 0; i < len; ++i) {
        const range_int32_t &r = ranges0[i % RANGE_CNT0];
        // generate a random 32‑bit value within [lo, hi]
        int64_t span = static_cast<int64_t>(r.hi) - static_cast<int64_t>(r.lo) + 1;
        int64_t rnd = static_cast<int64_t>(std::rand()) % span;
        arr[i] = static_cast<int32_t>(r.lo + rnd);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (cumulative sum)                                      */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int32_t *in, int32_t *ref, uint32_t size) {
    int32_t sum = 0;
    for (uint32_t i = 0; i < size; ++i) {
        sum += in[i];
        ref[i] = sum;
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorIntegrateAWTest : public ::testing::Test {
protected:
    int32_t input_arr[ARR_LEN];
    int32_t output[ARR_LEN];
    int32_t ref_output[ARR_LEN];

    void SetUp() override {
        fill_random_range_int32(input_arr, ARR_LEN);
        generate_ref_output(input_arr, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorIntegrateAWTest, InvalidInputs) {
    // 1) input NULL, output valid
    EXPECT_EQ(qhblas_hvx_vector_integrate_aw(nullptr, output, ARR_LEN), -1);

    // 2) input valid, output NULL
    EXPECT_EQ(qhblas_hvx_vector_integrate_aw(input_arr, nullptr, ARR_LEN), -1);

    // 3) length == 0 (both pointers valid)
    EXPECT_EQ(qhblas_hvx_vector_integrate_aw(input_arr, output, 0), -1);

    // 4) both pointers NULL, length > 0
    EXPECT_EQ(qhblas_hvx_vector_integrate_aw(nullptr, nullptr, ARR_LEN), -1);

    // 5) both pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_integrate_aw(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorIntegrateAWTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_integrate_aw(input_arr, output, ARR_LEN), 0);

    // Verify each element against the reference output
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone main (optional – required if compiled without external runner) */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
