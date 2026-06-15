#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_h_vector_self_min_ah.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_h_vector_self_min_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (int16 min/max ranges)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16          -> fill_random_range_int16() helper
 *   - TEST_INVALID_INPUT_A1    -> Explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_SCALAR_INT16   -> Explicit call, EXPECT_EQ for return value,
 *                                  then element‑wise EXPECT_EQ against reference
 *   - generate_ref_output       -> generate_ref_output() helper (scalar min)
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

struct range_int16_t {
    int16_t lo;
    int16_t hi;
};

static const range_int16_t ranges0[] = {
    { std::numeric_limits<int16_t>::min(), static_cast<int16_t>(-1000) },
    { static_cast<int16_t>(-1000), static_cast<int16_t>(1000) },
    { static_cast<int16_t>(1000), std::numeric_limits<int16_t>::max() }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT16)                             */
/* -------------------------------------------------------------------------- */
static void fill_random_range_int16(int16_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        // generate a random value within [lo, hi]
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        int32_t rnd = static_cast<int32_t>(rand()) % (span + 1);
        arr[i] = static_cast<int16_t>(r.lo + rnd);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static int16_t generate_ref_output(const int16_t *in, uint32_t size) {
    int16_t min_val = in[0];
    for (uint32_t i = 1; i < size; ++i) {
        if (in[i] < min_val) {
            min_val = in[i];
        }
    }
    return min_val;
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class HVectorSelfMinAHTest : public ::testing::Test {
protected:
    int16_t input_arr[ARR_LEN];
    int16_t output;          // scalar output
    int16_t ref_output;      // reference scalar result

    void SetUp() override {
        // Initialise the whole array with random values in the defined ranges
        fill_random_range_int16(input_arr, ARR_LEN);
        // Compute reference result for the whole buffer
        ref_output = generate_ref_output(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(HVectorSelfMinAHTest, InvalidInputs) {
    // 1) valid input, valid output pointer, length == 0
    EXPECT_EQ(qhblas_hvx_h_vector_self_min_ah(input_arr, &output, 0), -1);

    // 2) valid input, NULL output pointer, non‑zero length
    EXPECT_EQ(qhblas_hvx_h_vector_self_min_ah(input_arr, nullptr, ARR_LEN), -1);

    // 3) valid input, NULL output pointer, length == 0
    EXPECT_EQ(qhblas_hvx_h_vector_self_min_ah(input_arr, nullptr, 0), -1);

    // 4) NULL input pointer, valid output pointer, non‑zero length
    EXPECT_EQ(qhblas_hvx_h_vector_self_min_ah(nullptr, &output, ARR_LEN), -1);

    // 5) NULL input pointer, valid output pointer, length == 0
    EXPECT_EQ(qhblas_hvx_h_vector_self_min_ah(nullptr, &output, 0), -1);

    // 6) NULL input pointer, NULL output pointer, non‑zero length
    EXPECT_EQ(qhblas_hvx_h_vector_self_min_ah(nullptr, nullptr, ARR_LEN), -1);

    // 7) NULL input pointer, NULL output pointer, length == 0
    EXPECT_EQ(qhblas_hvx_h_vector_self_min_ah(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(HVectorSelfMinAHTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_h_vector_self_min_ah(input_arr, &output, ARR_LEN), 0);

    // Verify the scalar output against the reference value
    EXPECT_EQ(output, ref_output);
}

/* -------------------------------------------------------------------------- */
/* Entry point for standalone execution                                        */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
/**
 * GoogleTest Migration (patched) for test_vector_min_ah.c:
 * ------------------------------------------------------------
 * This version migrates the legacy C accuracy test for
 * qhblas_h_vector_self_min_ah into GoogleTest.
 *
 * Coverage retained:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, full length)
 *   - Typical flow (randomized data, reseeded)
 *   - Boundary checks (min across full range)
 *
 * Macro replacements:
 *   - INIT_INPUT_INT16   -> InitInputInt16() helper in SetUp()
 *   - TEST_INVALID_INPUT_A1 -> explicit EXPECT_EQ checks in InvalidInputs test
 *   - TEST_INPUT_SCALAR_INT16 -> explicit call + reference comparison in Accuracy tests
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include "qhmath.h"
#include "qhblas.h"

/* -------------------------------------------------------------------------- */
/* Constants and helper types (mirroring the original test)                  */
static const size_t ARR_LEN = 128;   // typical length used in qhblas_test.h

struct RangeU16 {
    int16_t lo;
    int16_t hi;
};

static const RangeU16 ranges0[] = {
    {  INT16_MIN, -1000      },
    { -1000,      -100       },
    { -100,        100       },
    {  100,        1000      },
    {  1000,       INT16_MAX }
};

/* -------------------------------------------------------------------------- */
/* Test fixture */
class VectorMinAhTest : public ::testing::Test {
protected:
    int16_a8_t input_arr[ARR_LEN];
    int16_t   output;   // scalar result from the kernel

    void SetUp() override {
        std::srand(12345);               // deterministic seed for reproducibility
        InitInputInt16(input_arr, ARR_LEN);
    }

    /* Fill an int16_a8_t array with random values spread across the defined ranges */
    void InitInputInt16(int16_a8_t* arr, size_t len) {
        const size_t seg_cnt = sizeof(ranges0) / sizeof(ranges0[0]);
        const size_t seg_len = (len / seg_cnt) ? (len / seg_cnt) : 1;
        for (size_t i = 0; i < len; ++i) {
            size_t seg = std::min(i / seg_len, seg_cnt - 1);
            int16_t lo = ranges0[seg].lo;
            int16_t hi = ranges0[seg].hi;
            int32_t range = static_cast<int32_t>(hi) - static_cast<int32_t>(lo);
            int16_t val = static_cast<int16_t>(lo + (range * std::rand() / RAND_MAX));
            arr[i] = val;
        }
    }

    /* Reference implementation: compute the minimum element of the first `size` entries */
    static int16_t GenerateReferenceMin(const int16_a8_t* arr, uint32_t size) {
        int16_t min_val = arr[0];
        for (uint32_t i = 0; i < size; ++i) {
            if (arr[i] < min_val) min_val = arr[i];
        }
        return min_val;
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid input tests – mirrors TEST_INVALID_INPUT_A1 */
TEST_F(VectorMinAhTest, InvalidInputs) {
    // Helper lambda to call the kernel and capture return value
    auto call = [&](int16_a8_t* in, int16_t* out, uint32_t sz) {
        return qhblas_h_vector_self_min_ah(in, out, sz);
    };

    // Expected error return is -1 for all invalid combos
    EXPECT_EQ(call(input_arr, &output, 0), -1);
    EXPECT_EQ(call(input_arr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(call(input_arr, nullptr, 0), -1);
    EXPECT_EQ(call(nullptr, &output, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr, &output, 0), -1);
    EXPECT_EQ(call(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr, nullptr, 0), -1);

    // Valid case – should succeed (return 0)
    EXPECT_EQ(call(input_arr, &output, static_cast<uint32_t>(ARR_LEN)), 0);
}

/* -------------------------------------------------------------------------- */
/* Accuracy test with the default seeded data */
TEST_F(VectorMinAhTest, AccuracyFullLength) {
    ASSERT_EQ(qhblas_h_vector_self_min_ah(input_arr, &output,
                                          static_cast<uint32_t>(ARR_LEN)), 0);
    int16_t ref = GenerateReferenceMin(input_arr, static_cast<uint32_t>(ARR_LEN));
    EXPECT_EQ(output, ref);
}

/* -------------------------------------------------------------------------- */
/* Randomized reseed test to exercise different data distributions */
TEST_F(VectorMinAhTest, RandomizedReseededAccuracy) {
    std::srand(54321);                     // new seed
    InitInputInt16(input_arr, ARR_LEN);    // re‑populate array

    ASSERT_EQ(qhblas_h_vector_self_min_ah(input_arr, &output,
                                          static_cast<uint32_t>(ARR_LEN)), 0);
    int16_t ref = GenerateReferenceMin(input_arr, static_cast<uint32_t>(ARR_LEN));
    EXPECT_EQ(output, ref);
}

/* -------------------------------------------------------------------------- */
/* Main entry point – omit if linking against gtest_main */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif
