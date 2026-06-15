#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_w_vector_dot_ah.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_hvx_w_vector_dot_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (different length values)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16          -> fill_random_range_int16() helper
 *   - TEST_INVALID_INPUT_A2    -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_SCALAR_INT16  -> Direct call to qhblas_hvx_w_vector_dot_ah and EXPECT_EQ on return
 *   - generate_ref_output      -> generate_ref_output() helper (scalar reference)
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <ctime>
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
    { -20000, -1000 },
    { -1000,  -100  },
    { -100,    100  },
    {  100,   1000  },
    { 1000,   20000 }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT16)                              */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int16(int16_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        // generate a random value within [lo, hi]
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo) + 1;
        int32_t rnd = static_cast<int32_t>(rand()) % span;
        arr[i] = static_cast<int16_t>(r.lo + rnd);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static int32_t generate_ref_output(const int16_t *a1, const int16_t *a2, uint32_t size) {
    int64_t acc = 0;   // use 64‑bit accumulator to avoid overflow during sum
    for (uint32_t i = 0; i < size; ++i) {
        acc += static_cast<int64_t>(a1[i]) * static_cast<int64_t>(a2[i]);
    }
    // The reference defined in the legacy test left‑shifts the sum by 1 (multiply by 2)
    return static_cast<int32_t>(acc << 1);
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorDotAHTest : public ::testing::Test {
protected:
    int16_t input_arr1[ARR_LEN];
    int16_t input_arr2[ARR_LEN];
    int32_t output;          // scalar output
    void SetUp() override {
        // Seed RNG once per test run
        static bool seeded = false;
        if (!seeded) {
            std::srand(static_cast<unsigned>(std::time(nullptr)));
            seeded = true;
        }
        fill_random_range_int16(input_arr1, ARR_LEN);
        fill_random_range_int16(input_arr2, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors entries with expect_res = -1)                 */
/* -------------------------------------------------------------------------- */
TEST_F(VectorDotAHTest, InvalidInputs) {
    // 1) both input pointers valid, output NULL
    EXPECT_EQ(qhblas_hvx_w_vector_dot_ah(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 2) both input pointers valid, length == 0
    EXPECT_EQ(qhblas_hvx_w_vector_dot_ah(input_arr1, input_arr2, &output, 0), -1);

    // 3) first input NULL, second valid, output valid
    EXPECT_EQ(qhblas_hvx_w_vector_dot_ah(nullptr, input_arr2, &output, ARR_LEN), -1);

    // 4) first input valid, second NULL, output valid
    EXPECT_EQ(qhblas_hvx_w_vector_dot_ah(input_arr1, nullptr, &output, ARR_LEN), -1);

    // 5) first input NULL, second NULL, output valid
    EXPECT_EQ(qhblas_hvx_w_vector_dot_ah(nullptr, nullptr, &output, ARR_LEN), -1);

    // 6) first input NULL, second NULL, output NULL, length > 0
    EXPECT_EQ(qhblas_hvx_w_vector_dot_ah(nullptr, nullptr, nullptr, ARR_LEN), -1);

    // 7) both inputs valid, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_w_vector_dot_ah(input_arr1, input_arr2, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorDotAHTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_w_vector_dot_ah(input_arr1, input_arr2, &output, ARR_LEN), 0);

    // Compute reference result
    int32_t ref = generate_ref_output(input_arr1, input_arr2, ARR_LEN);

    // Verify scalar output matches reference
    EXPECT_EQ(output, ref) << "Scalar dot product result mismatch";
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
