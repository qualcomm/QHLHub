#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_vector_hadamard_ah.c:
 * ------------------------------------------------------------
 * Original logic tested qhblas_vector_hadamard_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive case (valid arrays of length ARR_LEN)
 *   - Typical flow (randomized input values across three ranges)
 *   - Boundary checks (INT16_MIN/INT16_MAX ranges)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16   -> InitInputInt16() helper called in SetUp()
 *   - TEST_INVALID_INPUT_A2 -> Explicit EXPECT_EQ checks in InvalidInputs test
 *   - TEST_INPUT_AH2    -> Explicit call + element‑wise EXPECT_EQ against reference
 *   - generate_ref_output -> GenerateReferenceOutput() helper
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <limits.h>   // INT16_MIN, INT16_MAX
#include "qhmath.h"
#include "qhblas.h"

/* -------------------------------------------------------------------------- */
/* Configuration (mirrors original test)                                      */
static const size_t ARR_LEN = 128;   // same as original ARR_LEN macro

struct RangeU16 {
    int16_t lo;
    int16_t hi;
};

static const RangeU16 ranges0[] = {
    { INT16_MIN, static_cast<int16_t>(-100) },
    { static_cast<int16_t>(-100), static_cast<int16_t>(100) },
    { static_cast<int16_t>(100), INT16_MAX }
};

/* -------------------------------------------------------------------------- */
/* Helper functions                                                            */
static void InitInputInt16(int16_a8_t* arr, size_t len) {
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


/* Saturation helper for fixed‑point casts                                    */
static inline int16_t SaturateToInt16(int32_t val) {
    if (val > INT16_MAX) {
        return INT16_MAX;
    } else if (val < INT16_MIN) {
        return INT16_MIN;
    } else {
        return static_cast<int16_t>(val);
    }
}
/* Compute reference output using the same fixed‑point formula as the kernel */
static void GenerateReferenceOutput(const int16_a8_t* a,
                                    const int16_a8_t* b,
                                    int16_a8_t* ref,
                                    uint32_t size) {
    for (uint32_t i = 0; i < size; ++i) {
        int32_t ai = static_cast<int32_t>(a[i]);
        int32_t bi = static_cast<int32_t>(b[i]);

        // Q15 * Q15 -> Q30, then to Q15 with sign-aware rounding
        // Round-to-nearest, ties away from zero:
        // (prod + (prod >= 0 ? 0x4000 : 0x3FFF)) >> 15
        int32_t prod = ai * bi;
        int32_t val  = (prod + (prod >= 0 ? 0x4000 : 0x3FFF)) >> 15;

        ref[i] = SaturateToInt16(val);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture                                                                */
class VectorHadamardAhTest : public ::testing::Test {
protected:
    int16_a8_t input_arr1[ARR_LEN];
    int16_a8_t input_arr2[ARR_LEN];
    int16_a8_t output[ARR_LEN];
    int16_a8_t ref_output[ARR_LEN];

    void SetUp() override {
        std::srand(12345);               // deterministic seed
        InitInputInt16(input_arr1, ARR_LEN);
        InitInputInt16(input_arr2, ARR_LEN);
    }

    void ComputeReference() {
        GenerateReferenceOutput(input_arr1, input_arr2,
                                 ref_output,
                                 static_cast<uint32_t>(ARR_LEN));
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests                                                          */
TEST_F(VectorHadamardAhTest, InvalidInputs) {
    /* The original test_data array enumerates every combination.
       We reproduce the same checks explicitly. */
    EXPECT_EQ(qhblas_vector_hadamard_ah(input_arr1, input_arr2, output, 0),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(input_arr1, input_arr2, nullptr,
                                        static_cast<uint32_t>(ARR_LEN)),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(input_arr1, input_arr2, nullptr, 0),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(input_arr1, nullptr, output,
                                        static_cast<uint32_t>(ARR_LEN)),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(input_arr1, nullptr, output, 0),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(input_arr1, nullptr, nullptr,
                                        static_cast<uint32_t>(ARR_LEN)),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(input_arr1, nullptr, nullptr, 0),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(nullptr, input_arr2, output,
                                        static_cast<uint32_t>(ARR_LEN)),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(nullptr, input_arr2, output, 0),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(nullptr, input_arr2, nullptr,
                                        static_cast<uint32_t>(ARR_LEN)),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(nullptr, input_arr2, nullptr, 0),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(nullptr, nullptr, output,
                                        static_cast<uint32_t>(ARR_LEN)),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(nullptr, nullptr, output, 0),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(nullptr, nullptr, nullptr,
                                        static_cast<uint32_t>(ARR_LEN)),
              -1);
    EXPECT_EQ(qhblas_vector_hadamard_ah(nullptr, nullptr, nullptr, 0),
              -1);
}


TEST(SaturateToInt16Test, HandlesBoundaries) {
    EXPECT_EQ(SaturateToInt16(32767), 32767);   // within range
    EXPECT_EQ(SaturateToInt16(32768), 32767);   // saturates down
    EXPECT_EQ(SaturateToInt16(-32768), -32768); // within range
    EXPECT_EQ(SaturateToInt16(-32769), -32768); // saturates up
}

/* -------------------------------------------------------------------------- */
/* Accuracy test for the valid case                                            */
TEST_F(VectorHadamardAhTest, AccuracyFullLength) {
    ComputeReference();

    ASSERT_EQ(qhblas_vector_hadamard_ah(input_arr1, input_arr2, output,
                                        static_cast<uint32_t>(ARR_LEN)),
              0);

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Randomized re‑seeded accuracy test                                           */
TEST_F(VectorHadamardAhTest, RandomizedReseededAccuracy) {
    std::srand(54321);                     // different seed
    InitInputInt16(input_arr1, ARR_LEN);
    InitInputInt16(input_arr2, ARR_LEN);
    ComputeReference();

    ASSERT_EQ(qhblas_vector_hadamard_ah(input_arr1, input_arr2, output,
                                        static_cast<uint32_t>(ARR_LEN)),
              0);

    for (size_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_EQ(output[i], ref_output[i]) << "Mismatch at index " << i;
    }
}

/* -------------------------------------------------------------------------- */
/* Main entry point (optional – omit if linking with gtest_main)               */
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
