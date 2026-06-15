#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_sub_ah.c:
 * ---------------------------------------------------
 * Original logic tested qhblas_hvx_vector_sub_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges)
 *   - Boundary checks (int16_t saturation)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16          -> fill_random_range() helper
 *   - TEST_INVALID_INPUT_A2    -> Explicit EXPECT_EQ checks for each invalid combo
 *   - TEST_INPUT_AH2            -> Valid‑input test with EXPECT_EQ and element‑wise verification
 *   - generate_ref_output       -> generate_ref_output() helper mirroring the scalar reference
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <ctime>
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
    { INT16_MIN, static_cast<int16_t>(-100) },
    { static_cast<int16_t>(-100), static_cast<int16_t>(100) },
    { static_cast<int16_t>(100), INT16_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_INT16)                             */
/* -------------------------------------------------------------------------- */
static void fill_random_range(int16_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int16_t &r = ranges0[i % RANGE_CNT0];
        int32_t rnd = rand();                     // 0 .. RAND_MAX
        int32_t range = static_cast<int32_t>(r.hi) - static_cast<int32_t>(r.lo);
        arr[i] = static_cast<int16_t>(r.lo + (rnd * range) / RAND_MAX);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (mirrors generate_ref_output)                         */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const int16_t *a, const int16_t *b,
                                int16_t *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        int32_t diff = static_cast<int32_t>(a[i]) - static_cast<int32_t>(b[i]);
        if (diff > 32767) diff = 32767;
        else if (diff < -32768) diff = -32768;
        ref[i] = static_cast<int16_t>(diff);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers                                      */
/* -------------------------------------------------------------------------- */
class VectorSubAHTest : public ::testing::Test {
protected:
    int16_t input_arr1[ARR_LEN];
    int16_t input_arr2[ARR_LEN];
    int16_t output[ARR_LEN];
    int16_t ref_output[ARR_LEN];

    void SetUp() override {
        srand(static_cast<unsigned>(time(nullptr)));
        fill_random_range(input_arr1, ARR_LEN);
        fill_random_range(input_arr2, ARR_LEN);
        generate_ref_output(input_arr1, input_arr2, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors test_data entries with expect_res = -1)       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSubAHTest, InvalidInputs) {
    // 1) length == 0, valid pointers
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(input_arr1, input_arr2, output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(input_arr1, input_arr2, nullptr, ARR_LEN), -1);

    // 3) length == 0, output NULL
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(input_arr1, input_arr2, nullptr, 0), -1);

    // 4) second input NULL
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(input_arr1, nullptr, output, ARR_LEN), -1);

    // 5) second input NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(input_arr1, nullptr, output, 0), -1);

    // 6) second input NULL, output NULL
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(input_arr1, nullptr, nullptr, ARR_LEN), -1);

    // 7) second input NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(input_arr1, nullptr, nullptr, 0), -1);

    // 8) first input NULL
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(nullptr, input_arr2, output, ARR_LEN), -1);

    // 9) first input NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(nullptr, input_arr2, output, 0), -1);

    //10) first input NULL, output NULL
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(nullptr, input_arr2, nullptr, ARR_LEN), -1);

    //11) first input NULL, output NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(nullptr, input_arr2, nullptr, 0), -1);

    //12) both inputs NULL
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(nullptr, nullptr, output, ARR_LEN), -1);

    //13) both inputs NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(nullptr, nullptr, output, 0), -1);

    //14) both inputs NULL, output NULL
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(nullptr, nullptr, nullptr, ARR_LEN), -1);

    //15) all NULL, length == 0
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(nullptr, nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test (mirrors the successful test case)                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorSubAHTest, ValidInput) {
    // Execute the function under test
    EXPECT_EQ(qhblas_hvx_vector_sub_ah(input_arr1, input_arr2, output, ARR_LEN), 0);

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
/**
 * GoogleTest Migration Notes for test_vector_sub_ah.c:
 * ---------------------------------------------------
 * Original logic tested qhblas_vector_sub_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges/equivalence)
 *   - Boundary checks (saturation)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16   -> InitInputInt16() helper in SetUp()
 *   - TEST_INVALID_INPUT_A2 -> Explicit EXPECT_EQ checks in InvalidInputs test
 *   - TEST_INPUT_AH2     -> Explicit call + element‑wise EXPECT_EQ in Accuracy test
 *   - generate_ref_output -> GenerateReference() static method
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <climits>
#include <algorithm>
#include "qhmath.h"
#include "qhblas.h"

/* -------------------------------------------------------------------------- */
/* Constants (ARR_LEN is defined in the original test harness; we choose a   */
/* reasonable default for the migrated test).                                 */
static const size_t ARR_LEN = 128;

/* -------------------------------------------------------------------------- */
/* Helper structures mirroring the original test data definitions.            */
struct RangeI16 {
    int16_t lo;
    int16_t hi;
};

static const RangeI16 ranges0[] = {
    { INT16_MIN, static_cast<int16_t>(-100) },
    { -100,      100                     },
    { 100,       INT16_MAX               }
};

/* -------------------------------------------------------------------------- */
/* Test fixture.                                                             */
class VectorSubAhTest : public ::testing::Test {
protected:
    int16_a8_t input_arr1[ARR_LEN];
    int16_a8_t input_arr2[ARR_LEN];
    int16_a8_t output[ARR_LEN];
    int16_a8_t ref_output[ARR_LEN];

    /* Fill an array with random values drawn from the defined ranges. */
    void InitInputInt16(int16_a8_t* arr, size_t len) {
        const size_t seg_cnt = sizeof(ranges0) / sizeof(ranges0[0]);
        const size_t seg_len = (len / seg_cnt) ? (len / seg_cnt) : 1;
        for (size_t i = 0; i < len; ++i) {
            size_t seg = std::min(i / seg_len, seg_cnt - 1);
            int16_t lo = ranges0[seg].lo;
            int16_t hi = ranges0[seg].hi;
            int32_t range = static_cast<int32_t>(hi) - static_cast<int32_t>(lo);
            int16_t val = static_cast<int16_t>(lo + (range * std::rand()) / RAND_MAX);
            arr[i] = val;
        }
    }

    /* Reference implementation with saturation to int16 limits. */
    void GenerateReference(uint32_t size) {
        for (uint32_t i = 0; i < size; ++i) {
            int32_t diff = static_cast<int32_t>(input_arr1[i]) -
                           static_cast<int32_t>(input_arr2[i]);
            if (diff > 32767) diff = 32767;
            if (diff < -32768) diff = -32768;
            ref_output[i] = static_cast<int16_t>(diff);
        }
    }

    void SetUp() override {
        std::srand(12345);               // deterministic seed
        InitInputInt16(input_arr1, ARR_LEN);
        InitInputInt16(input_arr2, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input test – mirrors TEST_INVALID_INPUT_A2 macro.                  */
TEST_F(VectorSubAhTest, InvalidInputs) {
    // Helper lambda to avoid repetition
    auto call = [&](int16_a8_t* a, int16_a8_t* b,
                    int16_a8_t* out, uint32_t sz) -> int {
        return qhblas_vector_sub_ah(a, b, out, sz);
    };

    // size == 0
    EXPECT_EQ(call(input_arr1, input_arr2, output, 0), -1);

    // output == nullptr
    EXPECT_EQ(call(input_arr1, input_arr2, nullptr, static_cast<uint32_t>(ARR_LEN)), -1);
    EXPECT_EQ(call(input_arr1, input_arr2, nullptr, 0), -1);

    // b == nullptr
    EXPECT_EQ(call(input_arr1, nullptr, output, static_cast<uint32_t>(ARR_LEN)), -1);
    EXPECT_EQ(call(input_arr1, nullptr, output, 0), -1);
    EXPECT_EQ(call(input_arr1, nullptr, nullptr, static_cast<uint32_t>(ARR_LEN)), -1);
    EXPECT_EQ(call(input_arr1, nullptr, nullptr, 0), -1);

    // a == nullptr
    EXPECT_EQ(call(nullptr, input_arr2, output, static_cast<uint32_t>(ARR_LEN)), -1);
    EXPECT_EQ(call(nullptr, input_arr2, output, 0), -1);
    EXPECT_EQ(call(nullptr, input_arr2, nullptr, static_cast<uint32_t>(ARR_LEN)), -1);
    EXPECT_EQ(call(nullptr, input_arr2, nullptr, 0), -1);

    // both a and b nullptr
    EXPECT_EQ(call(nullptr, nullptr, output, static_cast<uint32_t>(ARR_LEN)), -1);
    EXPECT_EQ(call(nullptr, nullptr, output, 0), -1);
    EXPECT_EQ(call(nullptr, nullptr, nullptr, static_cast<uint32_t>(ARR_LEN)), -1);
    EXPECT_EQ(call(nullptr, nullptr, nullptr, 0), -1);

    // Valid case – should succeed
    EXPECT_EQ(call(input_arr1, input_arr2, output, static_cast<uint32_t>(ARR_LEN)), 0);
}

/* -------------------------------------------------------------------------- */
/* Accuracy test – mirrors TEST_INPUT_AH2 macro.                              */
TEST_F(VectorSubAhTest, AccuracyFullLength) {
    // Compute reference result
    GenerateReference(static_cast<uint32_t>(ARR_LEN));

    // Run the function under test
    ASSERT_EQ(qhblas_vector_sub_ah(input_arr1, input_arr2, output,
                                  static_cast<uint32_t>(ARR_LEN)), 0);

    // Compare each element
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Randomized reseed test – ensures robustness across different seeds.       */
TEST_F(VectorSubAhTest, RandomizedReseededAccuracy) {
    std::srand(54321);                     // different deterministic seed
    InitInputInt16(input_arr1, ARR_LEN);
    InitInputInt16(input_arr2, ARR_LEN);

    GenerateReference(static_cast<uint32_t>(ARR_LEN));

    ASSERT_EQ(qhblas_vector_sub_ah(input_arr1, input_arr2, output,
                                  static_cast<uint32_t>(ARR_LEN)), 0);

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point – omit if linking with gtest_main.                         */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif
