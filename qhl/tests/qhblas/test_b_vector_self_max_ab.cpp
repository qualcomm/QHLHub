#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_b_vector_self_max_ab.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_b_vector_self_max_ab with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, valid output scalar)
 *   - Typical flow (random int8 ranges)
 *   - Boundary checks (int8 min/max)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8          -> fill_random_range_int8() helper
 *   - TEST_INVALID_INPUT_A1   -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_SCALAR_INT16 -> Direct call to qhblas_hvx_b_vector_self_max_ab
 *   - generate_ref_output     -> Inline max‑search over the input buffer
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <limits>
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
    { std::numeric_limits<int8_t>::min(), static_cast<int8_t>(-50) },
    { static_cast<int8_t>(-50), static_cast<int8_t>(50) },
    { static_cast<int8_t>(50),  std::numeric_limits<int8_t>::max() }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT8)                              */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int8(int8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        int32_t rnd = rand() % (RAND_MAX + 1);               // 0 .. RAND_MAX
        arr[i] = static_cast<int8_t>(r.lo + (rnd * span) / RAND_MAX);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (max of the input buffer)                            */
/* -------------------------------------------------------------------------- */
static int8_t generate_ref_output(const int8_t *in, uint32_t size) {
    int8_t max_val = in[0];
    for (uint32_t i = 1; i < size; ++i) {
        if (in[i] > max_val) max_val = in[i];
    }
    return max_val;
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class BVectorSelfMaxABTest : public ::testing::Test {
protected:
    int8_t input_arr[ARR_LEN];
    int8_t output;          // scalar output from the kernel
    int8_t ref_output;      // reference max value

    void SetUp() override {
        fill_random_range_int8(input_arr, ARR_LEN);
        ref_output = generate_ref_output(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(BVectorSelfMaxABTest, InvalidInputs) {
    // 1) input valid, output pointer NULL
    EXPECT_EQ(qhblas_hvx_b_vector_self_max_ab(input_arr, nullptr, ARR_LEN), -1);

    // 2) input NULL, output valid
    EXPECT_EQ(qhblas_hvx_b_vector_self_max_ab(nullptr, &output, ARR_LEN), -1);

    // 3) length == 0 (both pointers valid)
    EXPECT_EQ(qhblas_hvx_b_vector_self_max_ab(input_arr, &output, 0), -1);

    // 4) both pointers NULL, length > 0
    EXPECT_EQ(qhblas_hvx_b_vector_self_max_ab(nullptr, nullptr, ARR_LEN), -1);

    // 5) both pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_b_vector_self_max_ab(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(BVectorSelfMaxABTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_b_vector_self_max_ab(input_arr, &output, ARR_LEN), 0);

    // Verify the scalar result matches the reference max
    EXPECT_EQ(output, ref_output) << "Computed max does not match reference";
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone main (optional – required only when compiled without a test runner) */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
