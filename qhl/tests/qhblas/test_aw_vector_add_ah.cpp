#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_aw_vector_add_ah.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_hvx_aw_vector_add_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (none specific beyond invalid/valid)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16          -> fill_random_int16() helper
 *   - TEST_INVALID_INPUT_A2    -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_AH2           -> Valid‑input test with reference generation and element‑wise EXPECT_EQ
 *   - generate_ref_output       -> generate_ref_output() helper (scalar addition)
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <ctime>
#include "qhmath.h"
#include "qhblas_hvx.h"

#ifndef ARR_LEN
#define ARR_LEN 1024   // fallback if not defined elsewhere
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_int16_t {
    int16_t lo;
    int16_t hi;
};

static const range_int16_t ranges0[] = {
    { INT16_MIN, static_cast<int16_t>(-100) },
    { static_cast<int16_t>(-100), static_cast<int16_t>(100) },
    { static_cast<int16_t>(100), INT16_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT16)                             */
/* -------------------------------------------------------------------------- */
static void fill_random_int16(int16_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        int32_t val = static_cast<int32_t>(r.lo) + static_cast<int32_t>(rnd * (r.hi - r.lo));
        arr[i] = static_cast<int16_t>(val);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int16_t *in1,
                                const int16_t *in2,
                                int32_t *ref,
                                uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = static_cast<int32_t>(in1[i]) + static_cast<int32_t>(in2[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class AwVectorAddAHTest : public ::testing::Test {
protected:
    int16_t input_arr1[ARR_LEN];
    int16_t input_arr2[ARR_LEN];
    int32_t output[ARR_LEN];
    int32_t ref_output[ARR_LEN];

    void SetUp() override {
        // Seed once per test run
        static bool seeded = false;
        if (!seeded) {
            srand(static_cast<unsigned>(time(nullptr)));
            seeded = true;
        }

        fill_random_int16(input_arr1, ARR_LEN);
        fill_random_int16(input_arr2, ARR_LEN);
        generate_ref_output(input_arr1, input_arr2, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(AwVectorAddAHTest, InvalidInputs) {
    // Helper lambda to call the function and check return value
    auto call_and_check = [&](int16_t *a1, int16_t *a2, int32_t *out, uint32_t len) {
        EXPECT_EQ(qhblas_hvx_aw_vector_add_ah(a1, a2, out, len), -1);
    };

    // 1) length == 0 (valid pointers)
    call_and_check(input_arr1, input_arr2, output, 0);

    // 2) output NULL
    call_and_check(input_arr1, input_arr2, nullptr, ARR_LEN);

    // 3) both pointers valid but length 0
    call_and_check(input_arr1, input_arr2, output, 0);

    // 4) first input NULL
    call_and_check(nullptr, input_arr2, output, ARR_LEN);
    call_and_check(nullptr, input_arr2, output, 0);
    call_and_check(nullptr, input_arr2, nullptr, ARR_LEN);
    call_and_check(nullptr, input_arr2, nullptr, 0);

    // 5) second input NULL
    call_and_check(input_arr1, nullptr, output, ARR_LEN);
    call_and_check(input_arr1, nullptr, output, 0);
    call_and_check(input_arr1, nullptr, nullptr, ARR_LEN);
    call_and_check(input_arr1, nullptr, nullptr, 0);

    // 6) both inputs NULL
    call_and_check(nullptr, nullptr, output, ARR_LEN);
    call_and_check(nullptr, nullptr, output, 0);
    call_and_check(nullptr, nullptr, nullptr, ARR_LEN);
    call_and_check(nullptr, nullptr, nullptr, 0);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(AwVectorAddAHTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_aw_vector_add_ah(input_arr1, input_arr2, output, ARR_LEN), 0);

    // Verify each element against the reference (exact integer addition)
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
