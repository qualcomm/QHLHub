/**
 * GoogleTest Migration Notes for test_vector_dot_af.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_f_vector_dot_af with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (random ranges/equivalence)
 *   - Boundary checks
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT   -> InitInputFloat() helper called in SetUp()
 *   - TEST_INVALID_INPUT_A2 -> Expanded into explicit EXPECT_EQ checks
 *   - TEST_INPUT_SCALAR_FLOAT -> Expanded into a full accuracy test using GenerateReferenceDot()
 *   - generate_ref_output -> GenerateReferenceDot() static method
 */

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include "qhmath.h"
#include "qhblas.h"

static const size_t ARR_LEN = 128;   // match the original test configuration

/* Added for dummy PR */

struct RangeF { float lo; float hi; };
static const RangeF ranges0[] = {
    { -1.0f,   -0.001f },
    { -0.001f, -0.0f   },
    {  0.0f,    0.001f },
    {  0.001f,  1.0f   }
};

class VectorDotAfTest : public ::testing::Test {
protected:
    float_a8_t input_arr1[ARR_LEN];
    float_a8_t input_arr2[ARR_LEN];

    void SetUp() override {
        std::srand(12345);               // deterministic seed for reproducibility
        InitInputFloat(input_arr1, ARR_LEN);
        InitInputFloat(input_arr2, ARR_LEN);
    }

    // Replicates the behaviour of INIT_INPUT_FLOAT macro used in the legacy test.
    void InitInputFloat(float_a8_t* arr, size_t len) {
        const size_t seg_cnt = sizeof(ranges0) / sizeof(ranges0[0]);
        const size_t seg_len = (len / seg_cnt) ? (len / seg_cnt) : 1;
        for (size_t i = 0; i < len; ++i) {
            size_t seg = std::min(i / seg_len, seg_cnt - 1);
            float lo = ranges0[seg].lo;
            float hi = ranges0[seg].hi;
            float rnd = lo + (hi - lo) *
                (static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX));
            arr[i] = rnd;
        }
    }

    // Reference dot‑product used for accuracy comparison.
    static float GenerateReferenceDot(const float_a8_t* a,
                                      const float_a8_t* b,
                                      uint32_t size) {
        float acc = 0.0f;
        for (uint32_t i = 0; i < size; ++i) {
            acc += a[i] * b[i];
        }
        return acc;
    }
};

TEST_F(VectorDotAfTest, InvalidInputsExplicit) {
    float out_scalar = 0.0f;

    // All combinations that should return -1 (error)
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, input_arr2, &out_scalar, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, input_arr2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, input_arr2, nullptr, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, nullptr, &out_scalar, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, nullptr, &out_scalar, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(input_arr1, nullptr, nullptr, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, input_arr2, &out_scalar, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, input_arr2, &out_scalar, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, input_arr2, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, input_arr2, nullptr, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, nullptr, &out_scalar, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, nullptr, &out_scalar, 0), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, nullptr, nullptr, ARR_LEN), -1);
    EXPECT_EQ(qhblas_f_vector_dot_af(nullptr, nullptr, nullptr, 0), -1);

    // Valid case – should succeed and produce correct dot product
    out_scalar = 0.0f;
    ASSERT_EQ(qhblas_f_vector_dot_af(input_arr1, input_arr2, &out_scalar,
                                    static_cast<uint32_t>(ARR_LEN)), 0);
    float ref = GenerateReferenceDot(input_arr1, input_arr2,
                                    static_cast<uint32_t>(ARR_LEN));
    EXPECT_NEAR(out_scalar, ref, 1e-6f);
}

TEST_F(VectorDotAfTest, AccuracyFullLength) {
    float out = 0.0f;
    ASSERT_EQ(qhblas_f_vector_dot_af(input_arr1, input_arr2, &out,
                                    static_cast<uint32_t>(ARR_LEN)), 0);
    float ref = GenerateReferenceDot(input_arr1, input_arr2,
                                    static_cast<uint32_t>(ARR_LEN));
    EXPECT_NEAR(out, ref, 1e-6f);
}

TEST_F(VectorDotAfTest, RandomizedReseededAccuracy) {
    std::srand(54321);                     // different seed to vary data
    InitInputFloat(input_arr1, ARR_LEN);
    InitInputFloat(input_arr2, ARR_LEN);

    float out = 0.0f;
    ASSERT_EQ(qhblas_f_vector_dot_af(input_arr1, input_arr2, &out,
                                    static_cast<uint32_t>(ARR_LEN)), 0);
    float ref = GenerateReferenceDot(input_arr1, input_arr2,
                                    static_cast<uint32_t>(ARR_LEN));
    EXPECT_NEAR(out, ref, 1e-6f);
}

// If linking without gtest_main, provide a main entry point.
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}