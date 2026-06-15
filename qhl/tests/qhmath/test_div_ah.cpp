#if RUN_ON_HVX == 1

/**
 * GoogleTest Migration Notes for test_div_ah.c:
 * ------------------------------------------------
 * Original logic tested qhmath_hvx_div_ah with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid random arrays)
 *   - Typical flow (varying vector lengths)
 *   - Boundary checks (tolerance on output)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_INT16   -> std::mt19937 + uniform_int_distribution
 *   - TEST_INVALID_INPUT_A2 -> explicit calls checking return value
 *   - generate_ref_output   -> GenerateReference() helper method
 *   - loops over sizes      -> for‑loop inside a TEST_F case
 *   - EXPECT_* assertions   -> EXPECT_EQ / EXPECT_LE / EXPECT_NEAR
 */

#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <random>
#include <limits>
#include "qhmath_hvx.h"   // original header containing qhmath_hvx_div_ah
#include "qhmath.h"       // may be required for type definitions

// ---------------------------------------------------------------------------
// Helper constants (mirroring the original test file)
static const float SCALE_Q15 = 32768.0f;   // 2^15
static const float SCALE_Q8  = 256.0f;    // 2^8
static const float QFORMAT_IN  = SCALE_Q15;
static const float QFORMAT_OUT = SCALE_Q8;
static const int16_t TOLERANCE = 32;      // allowed absolute error in Q8 format
static const size_t ARR_LEN = 256;        // size used for the test vectors

// ---------------------------------------------------------------------------
// Test fixture providing common data and helpers
class DivAhTest : public ::testing::Test {
protected:
    std::vector<int16_t> input_arr1;
    std::vector<int16_t> input_arr2;
    std::vector<int16_t> output;
    std::vector<int16_t> ref_output;

    // Random generator seeded with a fixed value for reproducibility
    std::mt19937 rng{0xDEADBEEF};

    // Fill a vector with random int16_t values covering the full range
    void FillRandom(std::vector<int16_t>& vec) {
        std::uniform_int_distribution<int32_t> dist(
            std::numeric_limits<int16_t>::min(),
            std::numeric_limits<int16_t>::max());
        for (auto& v : vec) {
            v = static_cast<int16_t>(dist(rng));
        }
    }

    // Compute reference output using the same algorithm as the original test
    void GenerateReference(uint32_t size) {
        for (uint32_t i = 0; i < size; ++i) {
            float numerator   = static_cast<float>(input_arr1[i]) / QFORMAT_IN;
            float denominator = static_cast<float>(input_arr2[i]) / QFORMAT_IN;
            float q = numerator / denominator;
            if (input_arr2[i] != 0)
                ref_output[i] = static_cast<int16_t>(q * QFORMAT_OUT);
            else
                ref_output[i] = static_cast<int16_t>(0x7fff);
        }
    }

    void SetUp() override {
        input_arr1.resize(ARR_LEN);
        input_arr2.resize(ARR_LEN);
        output.resize(ARR_LEN);
        ref_output.resize(ARR_LEN);

        FillRandom(input_arr1);
        FillRandom(input_arr2);
    }
};

// ---------------------------------------------------------------------------
// Invalid‑input tests – mimic TEST_INVALID_INPUT_A2 macro
TEST_F(DivAhTest, InvalidInputs) {
    // Helper lambda to invoke the function and capture the return code
    auto call = [&](int16_t* a, int16_t* b, int16_t* out, uint32_t size) -> int {
        return qhmath_hvx_div_ah(a, b, out, size);
    };

    // Expected error code for invalid arguments (as per original test_data)
    const int EXPECTED_ERR = -1;

    // 1. Null output pointer
    EXPECT_EQ(call(input_arr1.data(), input_arr2.data(), nullptr, ARR_LEN), EXPECTED_ERR);

    // 2. Zero size
    EXPECT_EQ(call(input_arr1.data(), input_arr2.data(), output.data(), 0), EXPECTED_ERR);

    // 3. Null first input
    EXPECT_EQ(call(nullptr, input_arr2.data(), output.data(), ARR_LEN), EXPECTED_ERR);

    // 4. Null second input
    EXPECT_EQ(call(input_arr1.data(), nullptr, output.data(), ARR_LEN), EXPECTED_ERR);

    // 5. Both inputs null
    EXPECT_EQ(call(nullptr, nullptr, output.data(), ARR_LEN), EXPECTED_ERR);

    // 6. All pointers null, zero size
    EXPECT_EQ(call(nullptr, nullptr, nullptr, 0), EXPECTED_ERR);

    // 7. Valid case – should succeed (return 0)
    EXPECT_EQ(call(input_arr1.data(), input_arr2.data(), output.data(), ARR_LEN), 0);
}

// ---------------------------------------------------------------------------
// Accuracy / functional tests – reproduces the main loop of the original file
TEST_F(DivAhTest, Accuracy) {
    // Pre‑compute reference results for the full length
    GenerateReference(ARR_LEN);

    // Test every vector length from 1 up to ARR_LEN
    for (uint32_t len = 1; len < ARR_LEN; ++len) {
        // Clear output buffer before each call (mirrors memset in original)
        std::fill(output.begin(), output.end(), 0);

        // Call the function under test
        int ret = qhmath_hvx_div_ah(input_arr1.data(),
                                    input_arr2.data(),
                                    output.data(),
                                    len);
        // The function is expected to return 0 for valid inputs
        EXPECT_EQ(ret, 0) << "Return code mismatch for length " << len;

        // Verify each element up to 'len' against the reference, within tolerance
        for (uint32_t i = 0; i < len; ++i) {
            int16_t diff = static_cast<int16_t>(ref_output[i] - output[i]);
            int16_t abs_diff = diff < 0 ? -diff : diff;
            EXPECT_LE(abs_diff, TOLERANCE)
                << "Mismatch at index " << i << " for length " << len
                << "\n  input1 = " << input_arr1[i]
                << "\n  input2 = " << input_arr2[i]
                << "\n  expected (Q8) = " << ref_output[i]
                << "\n  actual   (Q8) = " << output[i];
        }
    }
}
int main(int argc, char** argv) {
  ::testing::InitGoogleTest(&argc, argv);
  return RUN_ALL_TESTS();
}

#else

int main() { return 0; }

#endif // RUN_ON_HVX == 1
