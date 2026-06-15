#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_i_vector_norm_aw.c:
 * -------------------------------------------------------
 * Original logic tested qhblas_hvx_i_vector_norm_aw with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (none specific beyond invalid/valid)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT32          -> fill_random_range_int32() helper
 *   - TEST_INVALID_INPUT_A1    -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_SCALAR_INT16  -> Direct call with valid buffers and EXPECT_EQ on return,
 *                                 followed by element‑wise comparison with reference output
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cmath>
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
    { INT32_MIN, -10000     },
    { -10000,    -1000      },
    { -1000,      1000      },
    {  1000,      10000     },
    {  10000,     INT32_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT32)                             */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int32(int32_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int32_t &r = ranges0[i % RANGE_CNT0];
        double rnd = static_cast<double>(rand()) / static_cast<double>(RAND_MAX);
        arr[i] = static_cast<int32_t>(r.lo + rnd * (static_cast<double>(r.hi) - r.lo));
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static int64_t compute_reference(const int32_t *arr, uint32_t size) {
    int64_t sum_sq = 0;
    for (uint32_t i = 0; i < size; ++i) {
        int64_t v = static_cast<int64_t>(arr[i]);
        sum_sq += v * v;
    }
    sum_sq <<= 1;                                   // left shift by 1
    double out_double = static_cast<double>(sum_sq) /
                        9223372036854775808.0;      // 2^63
    double out_sqrt = std::sqrt(out_double) *
                      9223372036854775808.0;
    return static_cast<int64_t>(out_sqrt);
}

/* -------------------------------------------------------------------------- */
/* Test fixture – reusable buffers                                            */
/* -------------------------------------------------------------------------- */
class VectorNormAWTest : public ::testing::Test {
protected:
    int32_t input_arr[ARR_LEN];
    int64_t output;
    int64_t reference;

    void SetUp() override {
        fill_random_range_int32(input_arr, ARR_LEN);
        reference = compute_reference(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorNormAWTest, InvalidInputs) {
    // 1) input NULL, output valid
    EXPECT_EQ(qhblas_hvx_i_vector_norm_aw(nullptr, &output, ARR_LEN), -1);

    // 2) input valid, output NULL
    EXPECT_EQ(qhblas_hvx_i_vector_norm_aw(input_arr, nullptr, ARR_LEN), -1);

    // 3) length == 0 (both pointers valid)
    EXPECT_EQ(qhblas_hvx_i_vector_norm_aw(input_arr, &output, 0), -1);

    // 4) both pointers NULL, length > 0
    EXPECT_EQ(qhblas_hvx_i_vector_norm_aw(nullptr, nullptr, ARR_LEN), -1);

    // 5) both pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_i_vector_norm_aw(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorNormAWTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_i_vector_norm_aw(input_arr, &output, ARR_LEN), 0);

    // Verify the computed output matches the reference value
    EXPECT_EQ(output, reference);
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
