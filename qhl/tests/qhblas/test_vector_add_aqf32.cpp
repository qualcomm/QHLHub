#if RUN_ON_HVX == 1
/**
 * GoogleTest Migration Notes for test_vector_add_aqf32.c:
 * ----------------------------------------------------
 * Original logic tested qhblas_hvx_vector_add_aqf32 with:
 *   - Invalid inputs (NULL pointers, zero size)
 *   - Positive cases (valid arrays)
 *   - Typical flow (varying vector lengths 1..ARR_LEN)
 *   - Boundary checks (tolerance 0.1f on element‑wise error)
 *
 * Original macros/logic and replacements:
 *   - INIT_INPUT_FLOAT          -> fill_random_range() helper
 *   - generate_ref_output()    -> generate_ref_output() helper (scalar float add)
 *   - memalign() allocations    -> aligned_alloc() in SetUp()
 *   - loops over lengths        -> explicit for‑loop inside TEST_F
 *   - printf‑based checks       -> EXPECT_NEAR / EXPECT_LE assertions
 */
 #if __HEXAGON_ARCH__ >= 68
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cmath>
#include "qhblas_hvx.h"
#include "qhmath_hvx.h"

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_float_t {
    float lo;
    float hi;
};

static const range_float_t ranges0[] = {
    { -1000.0f, -100.0f },
    { -100.0f,   100.0f },
    {  100.0f,  1000.0f }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper (mirrors INIT_INPUT_FLOAT)                             */
/* -------------------------------------------------------------------------- */
static void fill_random_range(float *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_float_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        arr[i] = r.lo + rnd * (r.hi - r.lo);
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation (scalar float addition)                               */
/* -------------------------------------------------------------------------- */
static void generate_ref_output(const float *a, const float *b,
                                float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = a[i] + b[i];
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture – holds reusable buffers and common helpers                  */
/* -------------------------------------------------------------------------- */
class VectorAddAQF32Test : public ::testing::Test {
protected:
    // Host‑side IEEE‑float buffers
    float   *h_input1;
    float   *h_input2;
    float   *h_output;
    float   *h_ref;

    // Quantized buffers (qf32_t is defined in the library headers)
    qf32_t  *q_input1;
    qf32_t  *q_input2;
    qf32_t  *q_output;

    void SetUp() override {
        // Allocate aligned buffers (128‑byte alignment matches original code)
        h_input1 = static_cast<float*>(aligned_alloc(128, sizeof(float) * ARR_LEN));
        h_input2 = static_cast<float*>(aligned_alloc(128, sizeof(float) * ARR_LEN));
        h_output = static_cast<float*>(aligned_alloc(128, sizeof(float) * ARR_LEN));
        h_ref    = static_cast<float*>(aligned_alloc(128, sizeof(float) * ARR_LEN));

        q_input1 = static_cast<qf32_t*>(aligned_alloc(128, sizeof(qf32_t) * ARR_LEN));
        q_input2 = static_cast<qf32_t*>(aligned_alloc(128, sizeof(qf32_t) * ARR_LEN));
        q_output = static_cast<qf32_t*>(aligned_alloc(128, sizeof(qf32_t) * ARR_LEN));

        ASSERT_NE(h_input1, nullptr);
        ASSERT_NE(h_input2, nullptr);
        ASSERT_NE(h_output, nullptr);
        ASSERT_NE(h_ref,    nullptr);
        ASSERT_NE(q_input1, nullptr);
        ASSERT_NE(q_input2, nullptr);
        ASSERT_NE(q_output, nullptr);

        // Initialise input arrays with random values in the defined ranges
        fill_random_range(h_input1, ARR_LEN);
        fill_random_range(h_input2, ARR_LEN);

        // Convert IEEE‑float inputs to qf32 format used by the HVX kernel
        qhmath_hvx_aqf32_convert_asf(h_input1, q_input1, ARR_LEN);
        qhmath_hvx_aqf32_convert_asf(h_input2, q_input2, ARR_LEN);

        // Compute reference output (still in IEEE‑float)
        generate_ref_output(h_input1, h_input2, h_ref, ARR_LEN);
    }

    void TearDown() override {
        free(h_input1);
        free(h_input2);
        free(h_output);
        free(h_ref);
        free(q_input1);
        free(q_input2);
        free(q_output);
    }

    // Helper to run the kernel for a given length and bring result back to float
    void run_kernel(uint32_t len) {
        // Zero‑out destination buffers before each run (mirrors original memset)
        std::memset(h_output, 0, sizeof(float) * ARR_LEN);
        std::memset(q_output, 0, sizeof(qf32_t) * ARR_LEN);

        // Execute the HVX vector‑add kernel
        qhblas_hvx_vector_add_aqf32(q_input1, q_input2, q_output, len);

        // Convert the quantised result back to IEEE‑float for comparison
        qhmath_hvx_asf_convert_aqf32(q_output, h_output, len);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests (mirrors expected error handling)                       */
/* -------------------------------------------------------------------------- */
TEST_F(VectorAddAQF32Test, InvalidInputs) {
    // All pointers valid, length zero – expect error (implementation returns -1)
    EXPECT_EQ(qhblas_hvx_vector_add_aqf32(q_input1, q_input2, q_output, 0), -1);

    // Input pointer A null
    EXPECT_EQ(qhblas_hvx_vector_add_aqf32(nullptr, q_input2, q_output, ARR_LEN), -1);

    // Input pointer B null
    EXPECT_EQ(qhblas_hvx_vector_add_aqf32(q_input1, nullptr, q_output, ARR_LEN), -1);

    // Output pointer null
    EXPECT_EQ(qhblas_hvx_vector_add_aqf32(q_input1, q_input2, nullptr, ARR_LEN), -1);

    // All pointers null, length zero
    EXPECT_EQ(qhblas_hvx_vector_add_aqf32(nullptr, nullptr, nullptr, 0), -1);
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test – iterates over all lengths 1..ARR_LEN                    */
/* -------------------------------------------------------------------------- */
TEST_F(VectorAddAQF32Test, ValidLengths) {
    const float tolerance = 0.1f;   // matches original test tolerance

    for (uint32_t len = 1; len <= ARR_LEN; ++len) {
        run_kernel(len);

        for (uint32_t i = 0; i < len; ++i) {
            float diff = std::fabs(h_ref[i] - h_output[i]);
            EXPECT_LE(diff, tolerance)
                << "Length " << len << ", index " << i
                << ": ref=" << h_ref[i] << " out=" << h_output[i];
        }
    }
}

/* -------------------------------------------------------------------------- */
/* Stand‑alone entry point (optional – gtest provides its own main)           */
/* -------------------------------------------------------------------------- */
int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else /* __HEXAGON_ARCH__ >= 68 */
#include <stdio.h>
int main()
{
    printf("Not supported!\n");
    return 0;
}
#endif /* __HEXAGON_ARCH__ >= 68 */
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
