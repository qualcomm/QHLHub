#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_w_vector_norm_ab.c:
 * -------------------------------------------------------
 * Original logic tested qhblas_hvx_w_vector_norm_ab with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid input array, valid output pointer, full length)
 *   - Typical flow (random int8 values drawn from three ranges)
 *   - Boundary checks (length == 0, NULL pointers)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT8          -> fill_random_int8_range() helper in SetUp()
 *   - TEST_INVALID_INPUT_A1   -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_SCALAR_INT16 -> Direct call to qhblas_hvx_w_vector_norm_ab and
 *                                 element‑wise comparison with generate_ref_output()
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <climits>
#include "qhblas_hvx.h"
#include "qhmath.h"
#include <cmath>

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures for range definition                                    */
/* -------------------------------------------------------------------------- */
struct range_int8_t {
    int8_t lo;
    int8_t hi;
};

/* Ranges used by the original test */
static const range_int8_t ranges0[] = {
    { INT8_MIN, static_cast<int8_t>(-50) },
    { static_cast<int8_t>(-50), static_cast<int8_t>(50) },
    { static_cast<int8_t>(50), INT8_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT8)                              */
/* -------------------------------------------------------------------------- */
static void fill_random_int8_range(int8_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int8_t &r = ranges0[i % RANGE_CNT0];
        // rand() returns [0, RAND_MAX]; scale to the range inclusive
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo) + 1;
        int32_t rnd = std::rand() % (span);
        arr[i] = static_cast<int8_t>(r.lo + rnd);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static int32_t generate_ref_output(const int8_t *in, uint32_t size) {
    int64_t sum_sq = 0;               // use 64‑bit to avoid overflow while summing
    for (uint32_t i = 0; i < size; ++i) {
        int32_t v = static_cast<int32_t>(in[i]);
        sum_sq += static_cast<int64_t>(v) * v;
    }
    // original algorithm: (sum_sq << 1) / 2^31 -> sqrt -> *2^31
    int64_t doubled = sum_sq << 1;    // multiply by 2
    float scaled = static_cast<float>(doubled) / 2147483648.0f; // 2^31
    float sqrt_scaled = qhmath_sqrt_f(scaled);
    float result_f = sqrt_scaled * 2147483648.0f;
    return static_cast<int32_t>(result_f);
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorNormABTest : public ::testing::Test {
protected:
    int8_t  input_arr[ARR_LEN];
    int32_t output;
    int32_t ref_output;

    void SetUp() override {
        std::srand(0); // deterministic seed for reproducibility
        fill_random_int8_range(input_arr, ARR_LEN);
        ref_output = generate_ref_output(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries with expect_res = -1)                 */
/* -------------------------------------------------------------------------- */
TEST_F(VectorNormABTest, InvalidInputs) {
    // 1) length == 0, valid pointers
    EXPECT_EQ(qhblas_hvx_w_vector_norm_ab(input_arr, &output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_w_vector_norm_ab(input_arr, nullptr, ARR_LEN), -1);

    // 3) output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_w_vector_norm_ab(input_arr, nullptr, 0), -1);

    // 4) input pointer NULL, valid output
    EXPECT_EQ(qhblas_hvx_w_vector_norm_ab(nullptr, &output, ARR_LEN), -1);

    // 5) input NULL, length == 0
    EXPECT_EQ(qhblas_hvx_w_vector_norm_ab(nullptr, &output, 0), -1);

    // 6) both pointers NULL, length > 0
    EXPECT_EQ(qhblas_hvx_w_vector_norm_ab(nullptr, nullptr, ARR_LEN), -1);

    // 7) both pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_w_vector_norm_ab(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorNormABTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_w_vector_norm_ab(input_arr, &output, ARR_LEN), 0);

    // Verify the scalar result against the reference
    EXPECT_EQ(output, ref_output);
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone entry point (optional – required if compiled directly)        */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
