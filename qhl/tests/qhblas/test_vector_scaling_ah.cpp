#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_vector_scaling_ah.c:
 * -------------------------------------------------------
 * Original logic tested qhblas_vector_scaling_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid arrays)
 *   - Typical flow (random ranges across INT16 spectrum)
 *   - Boundary checks (INT16_MIN / INT16_MAX extremes)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16   -> InitInputInt16() helper in SetUp()
 *   - TEST_INVALID_INPUT_SCALE -> Explicit EXPECT_EQ checks in InvalidInputs test
 *   - TEST_INPUT_SCALE_INT16   -> Call to qhblas_vector_scaling_ah followed by element‑wise EXPECT_EQ
 *   - generate_ref_output      -> GenerateReference() helper
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include "qhmath.h"
#include "qhblas.h"
#include "qhblas_test.h"   // may define ARR_LEN, range_uint16_t, etc.

// ---------------------------------------------------------------------------
// Fallback definitions if the original headers do not provide them
// ---------------------------------------------------------------------------
#ifndef ARR_LEN
#define ARR_LEN 128
#endif

// using int16_a8_t = int16_t;   // assumed alias from qhblas_test.h
// using uint16_a8_t = uint16_t;

struct RangeUint16 {
    int16_t lo;
    int16_t hi;
};

static const RangeUint16 ranges0[] = {
    {  INT16_MIN, -1000      },
    { -1000,      -100       },
    { -100,        100       },
    {  100,        1000      },
    {  1000,       INT16_MAX }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);
static const int16_t scale_factor = static_cast<int16_t>(0.3 * 32768); // same as original

// ---------------------------------------------------------------------------
// Helper functions
// ---------------------------------------------------------------------------
static void InitInputInt16(int16_a8_t* arr, size_t len) {
    // Distribute values across the defined ranges, mimicking INIT_INPUT_INT16 macro
    const size_t seg_len = (len / RANGE_CNT0) ? (len / RANGE_CNT0) : 1;
    for (size_t i = 0; i < len; ++i) {
        size_t seg = std::min(i / seg_len, RANGE_CNT0 - 1);
        int16_t lo = ranges0[seg].lo;
        int16_t hi = ranges0[seg].hi;
        // Random value in [lo, hi]
        int32_t range = static_cast<int32_t>(hi) - static_cast<int32_t>(lo);
        int32_t rnd = static_cast<int32_t>(std::rand()) % (range + 1);
        arr[i] = static_cast<int16_t>(lo + rnd);
    }
}

// Reference implementation used by the original test
static void GenerateReference(const int16_a8_t* in, int16_a8_t* ref, uint32_t size) {
    for (uint32_t i = 0; i < size; ++i) {
        // ((input * scale_factor) << 1 + 0x8000) >> 16
        int32_t prod = static_cast<int32_t>(in[i]) * static_cast<int32_t>(scale_factor);
        int32_t shifted = (prod << 1) + 0x8000;
        ref[i] = static_cast<int16_t>(shifted >> 16);
    }
}

// ---------------------------------------------------------------------------
// Test fixture
// ---------------------------------------------------------------------------
class VectorScalingAhTest : public ::testing::Test {
protected:
    int16_a8_t input_arr[ARR_LEN];
    int16_a8_t output[ARR_LEN];
    int16_a8_t ref_output[ARR_LEN];

    void SetUp() override {
        std::srand(12345);               // deterministic seed
        InitInputInt16(input_arr, ARR_LEN);
    }

    // Utility to run the reference generation for the current input buffer
    void ComputeReference() {
        GenerateReference(input_arr, ref_output, static_cast<uint32_t>(ARR_LEN));
    }
};

// ---------------------------------------------------------------------------
// Invalid input tests (mirrors TEST_INVALID_INPUT_SCALE macro)
// ---------------------------------------------------------------------------
TEST_F(VectorScalingAhTest, InvalidInputs) {
    // Helper lambda to call the function and check return value
    auto call = [&](int16_a8_t* in, int16_t sf, int16_a8_t* out, uint32_t sz) -> int {
        return qhblas_vector_scaling_ah(in, sf, out, sz);
    };

    // 1) size == 0 (valid pointers)
    EXPECT_EQ(call(input_arr, scale_factor, output, 0), -1);

    // 2) output == nullptr, size > 0
    EXPECT_EQ(call(input_arr, scale_factor, nullptr, ARR_LEN), -1);

    // 3) output == nullptr, size == 0
    EXPECT_EQ(call(input_arr, scale_factor, nullptr, 0), -1);

    // 4) input == nullptr, output valid, size > 0
    EXPECT_EQ(call(nullptr, scale_factor, output, ARR_LEN), -1);

    // 5) input == nullptr, size == 0
    EXPECT_EQ(call(nullptr, scale_factor, output, 0), -1);

    // 6) both input and output nullptr, size > 0
    EXPECT_EQ(call(nullptr, scale_factor, nullptr, ARR_LEN), -1);

    // 7) both input and output nullptr, size == 0
    EXPECT_EQ(call(nullptr, scale_factor, nullptr, 0), -1);

    // 8) Valid case – should succeed
    EXPECT_EQ(call(input_arr, scale_factor, output, static_cast<uint32_t>(ARR_LEN)), 0);
}

// ---------------------------------------------------------------------------
// Accuracy test for a full‑length vector (mirrors TEST_INPUT_SCALE_INT16 macro)
// ---------------------------------------------------------------------------
TEST_F(VectorScalingAhTest, AccuracyFullLength) {
    // Compute reference before invoking the library function
    ComputeReference();

    // Run the function under test
    ASSERT_EQ(qhblas_vector_scaling_ah(input_arr, scale_factor, output,
                                      static_cast<uint32_t>(ARR_LEN)), 0);

    // Compare each element against the reference
    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
    }
}

// ---------------------------------------------------------------------------
// Randomized reseed test to exercise typical flow across ranges
// ---------------------------------------------------------------------------
TEST_F(VectorScalingAhTest, RandomizedReseededAccuracy) {
    // Reseed and re‑initialize inputs to get a different random pattern
    std::srand(98765);
    InitInputInt16(input_arr, ARR_LEN);
    ComputeReference();

    ASSERT_EQ(qhblas_vector_scaling_ah(input_arr, scale_factor, output,
                                      static_cast<uint32_t>(ARR_LEN)), 0);

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
    }
}

// ---------------------------------------------------------------------------
// Main entry point (optional – omit if linking with gtest_main)
// ---------------------------------------------------------------------------
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
