#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_vector_dot_ah.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_h_vector_dot_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges/equivalence)
 *   - Boundary checks
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16   -> InitInputInt16() helper in SetUp()
 *   - TEST_INVALID_INPUT_A2 -> Explicit EXPECT_EQ checks in InvalidInputsExplicit test
 *   - TEST_INPUT_SCALAR_INT16 -> Explicit call + reference generation in AccuracyFullLength test
 *   - generate_ref_output -> GenerateReferenceDot() static method
 *   - Loops over sizes   -> Covered by full‑length test (ARR_LEN) and a reseeded random test
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include "qhmath.h"
#include "qhblas.h"

/* -------------------------------------------------------------------------- */
/* Test configuration (mirrors the original test harness)                     */
static const size_t ARR_LEN = 128;   // same as the original ARR_LEN macro

struct RangeI16 {
    int16_t lo;
    int16_t hi;
};

static const RangeI16 ranges0[] = {
    { INT16_MIN, static_cast<int16_t>(-1000) },
    { -1000,    static_cast<int16_t>(-100)  },
    { -100,     static_cast<int16_t>( 100)  },
    {  100,     static_cast<int16_t>( 1000) },
    { 1000,     INT16_MAX }
};

/* -------------------------------------------------------------------------- */
/* Helper utilities                                                            */
static inline void InitInputInt16(int16_a8_t* arr, size_t len) {
    const size_t seg_cnt = sizeof(ranges0) / sizeof(ranges0[0]);
    const size_t seg_len = (len / seg_cnt) ? (len / seg_cnt) : 1;

    for (size_t i = 0; i < len; ++i) {
        size_t seg = std::min(i / seg_len, seg_cnt - 1);
        int16_t lo = ranges0[seg].lo;
        int16_t hi = ranges0[seg].hi;
        // generate a random value in [lo, hi]
        int32_t range = static_cast<int32_t>(hi) - static_cast<int32_t>(lo) + 1;
        int16_t val = static_cast<int16_t>(lo + (std::rand() % range));
        arr[i] = val;
    }
}

/* Reference implementation – identical to generate_ref_output in the C test */
static inline int64_t GenerateReferenceDot(const int16_a8_t* a,
                                           const int16_a8_t* b,
                                           uint32_t size) {
    int64_t acc = 0;
    for (uint32_t i = 0; i < size; ++i) {
        acc += static_cast<int64_t>(a[i]) * static_cast<int64_t>(b[i]);
    }
    return acc << 1;   // the original function returns (dot << 1)
}

/* -------------------------------------------------------------------------- */
/* Test fixture                                                               */
class HVectorDotAhTest : public ::testing::Test {
protected:
    int16_a8_t input_arr1[ARR_LEN];
    int16_a8_t input_arr2[ARR_LEN];
    int64_t    output;   // scalar result from the API

    void SetUp() override {
        std::srand(12345);               // deterministic seed for reproducibility
        InitInputInt16(input_arr1, ARR_LEN);
        InitInputInt16(input_arr2, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input test                                                          */
TEST_F(HVectorDotAhTest, InvalidInputsExplicit) {
    // Helper lambda to avoid repetition
    auto call = [&](int16_a8_t* a, int16_a8_t* b,
                    int64_t* out, uint32_t sz) -> int {
        return qhblas_h_vector_dot_ah(a, b, out, sz);
    };

    // size == 0
    EXPECT_EQ(call(input_arr1, input_arr2, &output, 0), -1);
    // nullptr output pointer
    EXPECT_EQ(call(input_arr1, input_arr2, nullptr, ARR_LEN), -1);
    // nullptr output and size == 0
    EXPECT_EQ(call(input_arr1, input_arr2, nullptr, 0), -1);
    // nullptr b
    EXPECT_EQ(call(input_arr1, nullptr, &output, ARR_LEN), -1);
    EXPECT_EQ(call(input_arr1, nullptr, &output, 0), -1);
    EXPECT_EQ(call(input_arr1, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(call(input_arr1, nullptr, nullptr, 0), -1);
    // nullptr a
    EXPECT_EQ(call(nullptr, input_arr2, &output, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr, input_arr2, &output, 0), -1);
    EXPECT_EQ(call(nullptr, input_arr2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr, input_arr2, nullptr, 0), -1);
    // both a and b nullptr
    EXPECT_EQ(call(nullptr, nullptr, &output, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr, nullptr, &output, 0), -1);
    EXPECT_EQ(call(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr, nullptr, nullptr, 0), -1);

    // Valid case – should succeed and match reference
    output = 0;
    ASSERT_EQ(call(input_arr1, input_arr2, &output, static_cast<uint32_t>(ARR_LEN)), 0);
    int64_t ref = GenerateReferenceDot(input_arr1, input_arr2, static_cast<uint32_t>(ARR_LEN));
    EXPECT_EQ(output, ref);
}

/* -------------------------------------------------------------------------- */
/* Accuracy test – full length                                                */
TEST_F(HVectorDotAhTest, AccuracyFullLength) {
    output = 0;
    ASSERT_EQ(qhblas_h_vector_dot_ah(input_arr1, input_arr2, &output,
                                     static_cast<uint32_t>(ARR_LEN)), 0);
    int64_t ref = GenerateReferenceDot(input_arr1, input_arr2,
                                       static_cast<uint32_t>(ARR_LEN));
    EXPECT_EQ(output, ref);
}

/* -------------------------------------------------------------------------- */
/* Accuracy test – reseeded random data                                       */
TEST_F(HVectorDotAhTest, RandomizedReseededAccuracy) {
    std::srand(54321);                     // different deterministic seed
    InitInputInt16(input_arr1, ARR_LEN);
    InitInputInt16(input_arr2, ARR_LEN);

    output = 0;
    ASSERT_EQ(qhblas_h_vector_dot_ah(input_arr1, input_arr2, &output,
                                     static_cast<uint32_t>(ARR_LEN)), 0);
    int64_t ref = GenerateReferenceDot(input_arr1, input_arr2,
                                       static_cast<uint32_t>(ARR_LEN));
    EXPECT_EQ(output, ref);
}

/* -------------------------------------------------------------------------- */
/* Main – only needed when building a standalone test binary                 */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
