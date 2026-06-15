#if RUN_ON_HVX == 1
#if __HEXAGON_ARCH__ >= 68

#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "qhblas_hvx.h" 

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

static void fill_random_range_fp16(__fp16 *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_float_t &r = ranges0[i % RANGE_CNT0];
        float rnd = static_cast<float>(rand()) / static_cast<float>(RAND_MAX);
        float val = r.lo + rnd * (r.hi - r.lo);
        arr[i] = static_cast<__fp16>(val);
    }
}

static void generate_ref_output(const __fp16 *a, const __fp16 *b, float *ref, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        ref[i] = (a[i] > b[i]) ? static_cast<float>(a[i]) : static_cast<float>(b[i]);
    }
}

/* -------------------------------------------------------------------------- */
/* Test fixture                                                               */
/* -------------------------------------------------------------------------- */
class VectorMaxAHFTest : public ::testing::Test {
protected:
    __fp16 input_arr1[ARR_LEN];
    __fp16 input_arr2[ARR_LEN];
    __fp16 output[ARR_LEN];
    float  ref_output[ARR_LEN];

    void SetUp() override {
        fill_random_range_fp16(input_arr1, ARR_LEN);
        fill_random_range_fp16(input_arr2, ARR_LEN);
        generate_ref_output(input_arr1, input_arr2, ref_output, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid Inputs Test                                                        */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMaxAHFTest, InvalidInputs) {
    // FIX: Remove 'const' from in1 and in2 to match the function signature
    struct TestCase {
        __fp16 *in1;  
        __fp16 *in2;
        __fp16 *out;
        uint32_t len;
    };

    TestCase invalid_cases[] = {
        { nullptr,    nullptr,    output,     0 },
        { nullptr,    nullptr,    nullptr,    ARR_LEN },
        { nullptr,    nullptr,    nullptr,    0 },
        { nullptr,    input_arr2, output,     ARR_LEN },
        { nullptr,    input_arr2, output,     0 },
        { nullptr,    input_arr2, nullptr,    ARR_LEN },
        { nullptr,    input_arr2, nullptr,    0 },
        { input_arr1, nullptr,    output,     ARR_LEN },
        { input_arr1, nullptr,    output,     0 },
        { input_arr1, nullptr,    nullptr,    ARR_LEN },
        { input_arr1, nullptr,    nullptr,    0 },
        { input_arr1, input_arr2, nullptr,    ARR_LEN },
        { input_arr1, input_arr2, nullptr,    0 },
        { input_arr1, input_arr2, output,     0 },
        { input_arr1, input_arr2, nullptr,    0 }
    };

    for (const auto &tc : invalid_cases) {
        int ret = qhblas_hvx_vector_max_ahf(tc.in1, tc.in2, tc.out, tc.len);
        EXPECT_EQ(ret, -1) 
            << "Failed with inputs: "
            << "in1=" << (tc.in1 ? "ptr" : "null") << ", "
            << "in2=" << (tc.in2 ? "ptr" : "null") << ", "
            << "out=" << (tc.out ? "ptr" : "null") << ", "
            << "len=" << tc.len;
    }
}

/* -------------------------------------------------------------------------- */
/* Valid Input Test                                                           */
/* -------------------------------------------------------------------------- */
TEST_F(VectorMaxAHFTest, ValidInput) {
    // Directly call the function with valid class members
    int ret = qhblas_hvx_vector_max_ahf(input_arr1, input_arr2, output, ARR_LEN);
    EXPECT_EQ(ret, 0);

    const float tolerance = 1e-3f; 
    for (uint32_t i = 0; i < ARR_LEN; ++i) {
        EXPECT_NEAR(static_cast<float>(output[i]),
                    ref_output[i],
                    tolerance)
            << "Mismatch at index " << i;
    }
}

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
#endif
