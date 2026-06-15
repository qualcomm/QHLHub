#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_h_vector_self_max_ah.c:
 * ---------------------------------------------------------
 * Original logic tested qhblas_hvx_h_vector_self_max_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, valid output scalar)
 *   - Typical flow (random ranges for int16 values)
 *   - Boundary checks (INT16_MIN / INT16_MAX ranges)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16          -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A1    -> explicit EXPECT_EQ checks for each invalid case
 *   - TEST_INPUT_SCALAR_INT16   -> explicit call, EXPECT_EQ for return, and scalar comparison
 *   - generate_ref_output       -> generate_ref_max() helper (scalar max computation)
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <climits>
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
    { INT16_MIN, static_cast<int16_t>(-1000) },
    { static_cast<int16_t>(-1000), static_cast<int16_t>(1000) },
    { static_cast<int16_t>(1000), INT16_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT16)                              */
/* -------------------------------------------------------------------------- */
static void fill_random_range(int16_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        // generate a random value in [lo, hi]
        int32_t span = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        int16_t rnd = static_cast<int16_t>(rand() % (span + 1));
        arr[i] = static_cast<int16_t>(r.lo + rnd);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static int16_t generate_ref_max(const int16_t *in, uint32_t size) {
    int16_t max_val = in[0];
    for (uint32_t i = 1; i < size; ++i) {
        if (in[i] > max_val) {
            max_val = in[i];
        }
    }
    return max_val;
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class HVectorSelfMaxAHTest : public ::testing::Test {
protected:
    int16_t input_arr[ARR_LEN];
    int16_t output;   // scalar output

    void SetUp() override {
        fill_random_range(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(HVectorSelfMaxAHTest, InvalidInputs) {
    // 1) length == 0 (valid pointers)
    EXPECT_EQ(qhblas_hvx_h_vector_self_max_ah(input_arr, &output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_h_vector_self_max_ah(input_arr, nullptr, ARR_LEN), -1);

    // 3) both output NULL and length == 0
    EXPECT_EQ(qhblas_hvx_h_vector_self_max_ah(input_arr, nullptr, 0), -1);

    // 4) input pointer NULL, valid output
    EXPECT_EQ(qhblas_hvx_h_vector_self_max_ah(nullptr, &output, ARR_LEN), -1);

    // 5) input NULL, length == 0
    EXPECT_EQ(qhblas_hvx_h_vector_self_max_ah(nullptr, &output, 0), -1);

    // 6) both pointers NULL, length > 0
    EXPECT_EQ(qhblas_hvx_h_vector_self_max_ah(nullptr, nullptr, ARR_LEN), -1);

    // 7) both pointers NULL, length == 0
    EXPECT_EQ(qhblas_hvx_h_vector_self_max_ah(nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(HVectorSelfMaxAHTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_h_vector_self_max_ah(input_arr, &output, ARR_LEN), 0);

    // Compute reference max and compare
    int16_t ref = generate_ref_max(input_arr, ARR_LEN);
    EXPECT_EQ(output, ref) << "Computed max does not match reference";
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
 * GoogleTest Migration Notes for test_vector_max_ah.c:
 * ---------------------------------------------------
 * Original logic tested qhblas_h_vector_self_max_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, compare against reference max)
 *   - Typical flow (randomized input ranges)
 *   - Boundary checks (INT16_MIN / INT16_MAX ranges)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16   -> InitInputInt16() helper in SetUp()
 *   - TEST_INVALID_INPUT_A1 -> Explicit EXPECT_EQ checks in InvalidInputs test
 *   - TEST_INPUT_SCALAR_INT16 -> Explicit call + reference comparison in Accuracy tests
 *   - generate_ref_output -> GenerateReferenceMax() static helper
 *   - Loops over sizes   -> Direct use of constant ARR_LEN (can be parameterized later)
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <climits>
#include "qhmath.h"
#include "qhblas.h"

static const size_t ARR_LEN = 128;   // typical length used by the original test suite

/* -------------------------------------------------------------------------- *
 * Helper structures and data
 * -------------------------------------------------------------------------- */
struct RangeI16 { int16_t lo; int16_t hi; };
static const RangeI16 ranges0[] = {
    { INT16_MIN, static_cast<int16_t>(-1000) },
    { static_cast<int16_t>(-1000), static_cast<int16_t>(-100) },
    { static_cast<int16_t>(-100),  static_cast<int16_t>(100) },
    { static_cast<int16_t>(100),   static_cast<int16_t>(1000) },
    { static_cast<int16_t>(1000),  INT16_MAX }
};

/* -------------------------------------------------------------------------- *
 * Test fixture
 * -------------------------------------------------------------------------- */
class HVectorSelfMaxAhTest : public ::testing::Test {
protected:
    int16_a8_t input_arr[ARR_LEN];
    int16_t    output;

    void SetUp() override {
        std::srand(12345);               // deterministic seed for reproducibility
        InitInputInt16(input_arr, ARR_LEN);
    }

    // Fill the array with values spread across the defined ranges.
    void InitInputInt16(int16_a8_t* arr, size_t len) {
        const size_t seg_cnt = sizeof(ranges0) / sizeof(ranges0[0]);
        const size_t seg_len = (len / seg_cnt) ? (len / seg_cnt) : 1;
        for (size_t i = 0; i < len; ++i) {
            size_t seg = std::min(i / seg_len, seg_cnt - 1);
            int16_t lo = ranges0[seg].lo;
            int16_t hi = ranges0[seg].hi;
            // random value in [lo, hi]
            int32_t range = static_cast<int32_t>(hi) - static_cast<int32_t>(lo);
            int16_t val = static_cast<int16_t>(lo + (std::rand() % (range + 1)));
            arr[i] = val;
        }
    }

    // Reference implementation: maximum element of the first `size` entries.
    static int16_t GenerateReferenceMax(const int16_a8_t* arr, uint32_t size) {
        int16_t max = arr[0];
        for (uint32_t i = 0; i < size; ++i) {
            if (arr[i] > max) max = arr[i];
        }
        return max;
    }
};

/* -------------------------------------------------------------------------- *
 * Invalid‑input tests (mirroring TEST_INVALID_INPUT_A1)
 * -------------------------------------------------------------------------- */
TEST_F(HVectorSelfMaxAhTest, InvalidInputsExplicit) {
    // Helper lambda to call the function and capture the return code.
    auto call = [&](int16_a8_t* in, int16_t* out, uint32_t sz) {
        return qhblas_h_vector_self_max_ah(in, out, sz);
    };

    // 1) size == 0 (valid pointers)
    EXPECT_EQ(call(input_arr, &output, 0), -1);

    // 2) nullptr output pointer, valid size
    EXPECT_EQ(call(input_arr, nullptr, static_cast<uint32_t>(ARR_LEN)), -1);

    // 3) nullptr output pointer, size == 0
    EXPECT_EQ(call(input_arr, nullptr, 0), -1);

    // 4) nullptr input pointer, valid output pointer
    EXPECT_EQ(call(nullptr, &output, static_cast<uint32_t>(ARR_LEN)), -1);

    // 5) nullptr input pointer, size == 0
    EXPECT_EQ(call(nullptr, &output, 0), -1);

    // 6) both pointers nullptr, valid size
    EXPECT_EQ(call(nullptr, nullptr, static_cast<uint32_t>(ARR_LEN)), -1);

    // 7) both pointers nullptr, size == 0
    EXPECT_EQ(call(nullptr, nullptr, 0), -1);

    // 8) Valid case – should succeed (return 0)
    EXPECT_EQ(call(input_arr, &output, static_cast<uint32_t>(ARR_LEN)), 0);
}

/* -------------------------------------------------------------------------- *
 * Accuracy test with the default seed
 * -------------------------------------------------------------------------- */
TEST_F(HVectorSelfMaxAhTest, AccuracyFullLength) {
    ASSERT_EQ(qhblas_h_vector_self_max_ah(input_arr, &output,
                                          static_cast<uint32_t>(ARR_LEN)), 0);
    int16_t ref = GenerateReferenceMax(input_arr,
                                        static_cast<uint32_t>(ARR_LEN));
    EXPECT_EQ(output, ref);
}

/* -------------------------------------------------------------------------- *
 * Randomized reseed test to exercise different data distribution
 * -------------------------------------------------------------------------- */
TEST_F(HVectorSelfMaxAhTest, RandomizedReseededAccuracy) {
    std::srand(54321);                     // new seed
    InitInputInt16(input_arr, ARR_LEN);    // re‑populate with new random values

    ASSERT_EQ(qhblas_h_vector_self_max_ah(input_arr, &output,
                                          static_cast<uint32_t>(ARR_LEN)), 0);
    int16_t ref = GenerateReferenceMax(input_arr,
                                        static_cast<uint32_t>(ARR_LEN));
    EXPECT_EQ(output, ref);
}

/* -------------------------------------------------------------------------- *
 * Main entry point (optional – omit if linking with gtest_main)
 * -------------------------------------------------------------------------- */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif
