#if RUN_ON_HVX == 1
int main() { return 0; }
#else
/**
 * GoogleTest Migration Notes for test_cot_af.c:
 * -------------------------------------------------
 * Original logic tested qhmath_cot_af with:
 *   - Input generation covering standard range and singularities (near 0, PI)
 *   - Reference implementation using 1.0f / std::tan()
 *   - Error verification using a relative/absolute tolerance
 *
 * Original macros/logic and replacements:
 *   - Random data generation -> fillRandomInput() helper
 *   - Reference loop -> ref_cot_af() static function
 *   - Comparison logic -> GoogleTest ASSERT/EXPECT macros
 *   - Error Handling -> Added explicit check for INF vs INF comparison to prevent NaN diffs
 *
 * Fixes:
 *   - Handled cases where input values close to multiples of PI cause both reference
 *     and optimized kernel to return Infinity. Previously, (Inf - Inf) resulted
 *     in NaN, causing tolerance checks to fail.
 */

#include <gtest/gtest.h>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <limits>
#include <iostream>
#include "qhmath.h" // Assuming availability in build environment

#ifndef TEST_DATA_CNT
#define TEST_DATA_CNT 1024
#endif

// Tolerance for floating point comparisons
static const float TOLERANCE = 1e-4f; // Cotangent can be sensitive near asymptotes

/* Reference implementation: cot(x) = 1 / tan(x) */
static void ref_cot_af(const float* input, float* output, uint32_t size) {
    if (!input || !output) return;
    for (uint32_t i = 0; i < size; ++i) {
        // Handle explicit 0 to avoid potential div-by-zero exceptions if not masked
        // though strict IEEE754 defines 1.0/0.0 as Inf.
        float t = std::tan(input[i]);
        if (t == 0.0f) {
            output[i] = std::numeric_limits<float>::infinity();
        } else {
            output[i] = 1.0f / t;
        }
    }
}

class CotAfTest : public ::testing::Test {
protected:
    std::vector<float> input;
    std::vector<float> output;
    std::vector<float> ref;

    void SetUp() override {
        input.resize(TEST_DATA_CNT);
        output.resize(TEST_DATA_CNT);
        ref.resize(TEST_DATA_CNT);
        
        // Seed for reproducibility
        std::srand(0x12345678);

        // Generate inputs covering -2PI to +2PI to hit multiple asymptotes
        const float PI = 3.14159265f;
        for (uint32_t i = 0; i < TEST_DATA_CNT; ++i) {
            float r = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
            // Range: -2PI to +2PI
            input[i] = (r * 4.0f * PI) - (2.0f * PI); 
        }
        
        // Inject specific edge cases at indices 0-2 (Close to 0)
        input[0] = 0.0f;
        input[1] = 1e-10f; // Very small positive
        input[2] = -1e-10f; // Very small negative
    }
};

/* 
 * Test for accuracy against 1/tan(x)
 * Includes fix for Inf comparison at singularities
 */
TEST_F(CotAfTest, AccuracyCheck) {
    // 1. Run Reference
    ref_cot_af(input.data(), ref.data(), TEST_DATA_CNT);

    // 2. Run DUT (Device Under Test)
    int32_t status = qhmath_cot_af(input.data(), output.data(), TEST_DATA_CNT);
    ASSERT_EQ(status, 0) << "qhmath_cot_af returned failure status";

    // 3. Verify Results
    for (uint32_t i = 0; i < TEST_DATA_CNT; ++i) {
        float val_out = output[i];
        float val_ref = ref[i];

        // --- FIX: Handle Infinity cases explicitly ---
        // cot(x) hits Infinity at k*PI.
        if (std::isinf(val_out) && std::isinf(val_ref)) {
            // Check sign: +Inf must match +Inf, -Inf must match -Inf
            if ((val_out > 0) == (val_ref > 0)) {
                continue; // Match
            } else {
                // Mismatch in sign (e.g., one is +Inf, other is -Inf)
                EXPECT_TRUE(false) 
                    << "Sign mismatch for Infinity at index " << i 
                    << " Input: " << input[i]
                    << " Output: " << val_out 
                    << " Ref: " << val_ref;
                continue;
            }
        }

        // Standard difference check
        float diff = std::abs(val_out - val_ref);
        
        // Use relative error for large numbers
        if (std::abs(val_ref) > 1.0f) {
            diff /= std::abs(val_ref);
        }

        EXPECT_LE(diff, TOLERANCE) 
            << "Mismatch at index " << i << "\n"
            << "  Input:    " << input[i] << "\n"
            << "  Output:   " << val_out << "\n"
            << "  Expected: " << val_ref << "\n"
            << "  Diff:     " << diff;
    }
}

/* Invalid Input Test */
TEST_F(CotAfTest, InvalidInputs) {
    EXPECT_NE(qhmath_cot_af(nullptr, output.data(), TEST_DATA_CNT), 0);
    EXPECT_NE(qhmath_cot_af(input.data(), nullptr, TEST_DATA_CNT), 0);
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
