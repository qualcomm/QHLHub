#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_vector_norm_ah.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_h_vector_norm_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid array, non‑zero size)
 *   - Typical flow (random ranges across INT16 spectrum)
 *   - Boundary checks (minimum/maximum INT16 values)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16   -> InitInputInt16() helper in SetUp()
 *   - TEST_INVALID_INPUT_A1 -> Explicit EXPECT_EQ checks in InvalidInputs test
 *   - TEST_INPUT_SCALAR_INT16 -> Explicit call + reference comparison in Accuracy tests
 *   - generate_ref_output -> GenerateReferenceNorm() static helper
 *   - range_uint16_t / RANGE_CNT0 -> C++ struct RangeU16 and constexpr size_t
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include "qhmath.h"
#include "qhblas.h"

/* -------------------------------------------------------------------------- */
/* Configuration (match the original test environment)                        */
constexpr size_t ARR_LEN = 128;   // adjust if the original test uses a different length

/* -------------------------------------------------------------------------- */
/* Range definition used to populate the input vector                         */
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

constexpr size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Helper to fill an int16_a8_t array with values drawn from the defined ranges */
static void InitInputInt16(int16_a8_t* arr, size_t len) {
    // Distribute the total length evenly over the defined ranges
    size_t seg_len = (len / RANGE_CNT0) ? (len / RANGE_CNT0) : 1;
    for (size_t i = 0; i < len; ++i) {
        size_t seg = std::min(i / seg_len, RANGE_CNT0 - 1);
        int16_t lo = ranges0[seg].lo;
        int16_t hi = ranges0[seg].hi;
        // Random value in [lo, hi]
        int32_t r = lo + static_cast<int32_t>(std::rand()) % (static_cast<int32_t>(hi) - lo + 1);
        arr[i] = static_cast<int16_a8_t>(r);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference implementation – reproduces the calculation performed by the DUT */
static int32_t GenerateReferenceNorm(const int16_a8_t* arr, uint32_t size) {
    int64_t acc = 0;
    for (uint32_t i = 0; i < size; ++i) {
        acc += static_cast<int64_t>(arr[i]) * static_cast<int64_t>(arr[i]);
    }
    acc <<= 1;   // multiply by 2 as in the original reference

    // Convert to the same scaling used by the library:
    //   result = sqrt( acc / 2^31 ) * 2^16
    float norm_f = qhmath_sqrt_f(static_cast<float>(acc) / 2147483648.0f) * static_cast<float>(1 << 16);
    // Round to nearest integer (ties round up)
    int32_t result = static_cast<int32_t>(norm_f);
    if ((norm_f - result) >= 0.5f) {
        ++result;
    }
    return result;
}

/* -------------------------------------------------------------------------- */
/* Test fixture */
class HVectorNormAhTest : public ::testing::Test {
protected:
    int16_a8_t input_arr[ARR_LEN];
    int32_t    output;

    void SetUp() override {
        std::srand(12345);               // deterministic seed for reproducibility
        InitInputInt16(input_arr, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests – mirrors TEST_INVALID_INPUT_A1 macro */
TEST_F(HVectorNormAhTest, InvalidInputs) {
    // Helper lambda to invoke the DUT and check the return code
    auto call = [&](int16_a8_t* in, int32_t* out, uint32_t sz) -> int {
        return qhblas_h_vector_norm_ah(in, out, sz);
    };

    // 1) size == 0
    EXPECT_EQ(call(input_arr, &output, 0), -1);

    // 2) output pointer NULL
    EXPECT_EQ(call(input_arr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(call(input_arr, nullptr, 0), -1);

    // 3) input pointer NULL
    EXPECT_EQ(call(nullptr, &output, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr, &output, 0), -1);
    EXPECT_EQ(call(nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(call(nullptr, nullptr, 0), -1);

    // 4) Valid case – should succeed
    EXPECT_EQ(call(input_arr, &output, static_cast<uint32_t>(ARR_LEN)), 0);
}

/* -------------------------------------------------------------------------- */
/* Accuracy test – compares DUT result against the reference implementation */
TEST_F(HVectorNormAhTest, AccuracyFullLength) {
    ASSERT_EQ(qhblas_h_vector_norm_ah(input_arr, &output, static_cast<uint32_t>(ARR_LEN)), 0);
    int32_t ref = GenerateReferenceNorm(input_arr, static_cast<uint32_t>(ARR_LEN));
    EXPECT_EQ(output, ref);
}

/* -------------------------------------------------------------------------- */
/* Randomized reseed test – ensures function works with a different data set */
TEST_F(HVectorNormAhTest, RandomizedReseededAccuracy) {
    std::srand(54321);                 // different seed
    InitInputInt16(input_arr, ARR_LEN);

    ASSERT_EQ(qhblas_h_vector_norm_ah(input_arr, &output, static_cast<uint32_t>(ARR_LEN)), 0);
    int32_t ref = GenerateReferenceNorm(input_arr, static_cast<uint32_t>(ARR_LEN));
    EXPECT_EQ(output, ref);
}

/* -------------------------------------------------------------------------- */
/* Main entry point – omit if linking against gtest_main */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
