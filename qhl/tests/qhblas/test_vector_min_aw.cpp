#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_min_aw.c:
 * ---------------------------------------------------
 * Original logic tested qhblas_hvx_vector_min_aw with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (length zero, null pointers)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT32          -> fill_random_range_int32() helper
 *   - TEST_INVALID_INPUT_A2    -> Manual iteration over test_invalid[] with EXPECT_EQ
 *   - TEST_INPUT_AH2            -> Explicit call, EXPECT_EQ and element‑wise EXPECT_EQ checks
 *   - generate_ref_output       -> generate_ref_output() helper (scalar min)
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
        int32_t rnd = static_cast<int32_t>(rand() % span);
        arr[i] = r.lo + rnd;
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int32_t *a1,
                                const int32_t *a2,
                                int32_t *ref,
                                uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = (a1[i] < a2[i]) ? a1[i] : a2[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorMinAWTest : public ::testing::Test {
protected:
    int32_t input_arr1[ARR_LEN];
    int32_t input_arr2[ARR_LEN];
    int32_t output[ARR_LEN];
    int32_t ref_output[ARR_LEN];

    void SetUp() override {
        // Seed once per process
        static bool seeded = false;
        if (!seeded) {
            srand(static_cast<unsigned>(time(nullptr)));
            seeded = true;
        }

        fill_random_range_int32(input_arr1, ARR_LEN);
        fill_random_range_int32(input_arr2, ARR_LEN);
        generate_ref_output(input_arr1, input_arr2, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMinAWTest, InvalidInputs) {
    struct test_invalid {
        const int32_t *in1;
        const int32_t *in2;
        int32_t *out;
        uint32_t len;
        int32_t expect;
    };

    static const test_invalid test_data[] = {
        { input_arr1, input_arr2, output, 0,       -1 },
        { input_arr1, input_arr2, nullptr, ARR_LEN, -1 },
        { input_arr1, input_arr2, nullptr, 0,       -1 },
        { input_arr1, nullptr,   output, ARR_LEN, -1 },
        { input_arr1, nullptr,   output, 0,       -1 },
        { input_arr1, nullptr,   nullptr, ARR_LEN, -1 },
        { input_arr1, nullptr,   nullptr, 0,       -1 },
        { nullptr,   input_arr2, output, ARR_LEN, -1 },
        { nullptr,   input_arr2, output, 0,       -1 },
        { nullptr,   input_arr2, nullptr, ARR_LEN, -1 },
        { nullptr,   input_arr2, nullptr, 0,       -1 },
        { nullptr,   nullptr,   output, ARR_LEN, -1 },
        { nullptr,   nullptr,   output, 0,       -1 },
        { nullptr,   nullptr,   nullptr, ARR_LEN, -1 },
        { nullptr,   nullptr,   nullptr, 0,       -1 }
        // The valid case (expect == 0) is omitted here
    };

    for (const auto &tc : test_data) {
        int32_t ret = qhblas_hvx_vector_min_aw(
            const_cast<int32_t*>(tc.in1),
            const_cast<int32_t*>(tc.in2),
            tc.out,
            tc.len);
        EXPECT_EQ(ret, tc.expect) << "Failed for combination: "
                                  << "in1=" << (tc.in1 ? "valid" : "null")
                                  << ", in2=" << (tc.in2 ? "valid" : "null")
                                  << ", out=" << (tc.out ? "valid" : "null")
                                  << ", len=" << tc.len;
    }
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMinAWTest, ValidInput) {
    // Execute the function under test
    int32_t ret = qhblas_hvx_vector_min_aw(input_arr1, input_arr2, output, ARR_LEN);
    EXPECT_EQ(ret, 0);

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
