#if RUN_ON_HVX == 1
#include <gtest/gtest.h>
#include <cstdint>
#include <cstdlib>
#include <ctime>
#include "qhblas_hvx.h"

#ifndef ARR_LEN
#define ARR_LEN 1024
#endif

/* -------------------------------------------------------------------------- */
/* Helper structures and data                                                 */
/* -------------------------------------------------------------------------- */

struct range_int32_t {
    int32_t lo;
    int32_t hi;
};

static const range_int32_t ranges0[] = {
    { -200000, -10000  },
    { -10000,  -1000   },
    { -1000,    1000   },
    {  1000,    10000  },
    {  10000,   200000 }
};

static const size_t RANGE_CNT0 = sizeof(ranges0) / sizeof(ranges0[0]);

/* -------------------------------------------------------------------------- */
/* Random fill helper                                                         */
/* -------------------------------------------------------------------------- */
static void fill_random_range(int32_t *arr, uint32_t len) {
    for (uint32_t i = 0; i < len; ++i) {
        const range_int32_t &r = ranges0[i % RANGE_CNT0];
        double rnd = static_cast<double>(rand()) / static_cast<double>(RAND_MAX);
        arr[i] = static_cast<int32_t>(r.lo + rnd * (r.hi - r.lo));
    }
}

/* -------------------------------------------------------------------------- */
/* Reference generation                                                       */
/* -------------------------------------------------------------------------- */
static int32_t generate_ref_output(const int32_t *a1,
                                   const int32_t *a2,
                                   uint32_t size) {
    int32_t output = 0;
    for (uint32_t i = 0; i < size; ++i) {
        int64_t prod = static_cast<int64_t>(a1[i]) *
                       static_cast<int64_t>(a2[i]);
        // rounding as in original: add 0x40000000 then shift 31
        int32_t mpy = static_cast<int32_t>((prod + 0x40000000LL) >> 31);
        // saturate the most‑negative value
        if (mpy == 0x80000000) {
            mpy = 0x7fffffff;
        }
        output += mpy;
    }
    return output;
}

/* -------------------------------------------------------------------------- */
/* Structure describing invalid‑input test cases                              */
/* -------------------------------------------------------------------------- */
struct test_invalid {
    int32_t *input_arr1;
    int32_t *input_arr2;
    int32_t *output;
    uint32_t length;
    int32_t expect_res;
};

/* -------------------------------------------------------------------------- */
/* Test fixture                                                               */
/* -------------------------------------------------------------------------- */
class WVectorDotAwTest : public ::testing::Test {
protected:
    int32_t input_arr1[ARR_LEN];
    int32_t input_arr2[ARR_LEN];
    int32_t output;          // scalar output
    int32_t ref_output;      // reference scalar result

    void SetUp() override {
        static bool seeded = false;
        if (!seeded) {
            std::srand(static_cast<unsigned>(std::time(nullptr)));
            seeded = true;
        }
        fill_random_range(input_arr1, ARR_LEN);
        fill_random_range(input_arr2, ARR_LEN);
        ref_output = generate_ref_output(input_arr1, input_arr2, ARR_LEN);
    }
};

/* -------------------------------------------------------------------------- */
/* Invalid‑input tests                                                        */
/* -------------------------------------------------------------------------- */
TEST_F(WVectorDotAwTest, InvalidInputs) {
    // MOVED INSIDE: Now has access to 'this->input_arr1', etc.
    const test_invalid invalid_cases[] = {
        { nullptr, nullptr, nullptr, 0,       -1 },
        { nullptr, nullptr, nullptr, ARR_LEN, -1 },
        { nullptr, nullptr, &output, 0,       -1 },
        { nullptr, nullptr, &output, ARR_LEN, -1 },
        { nullptr, input_arr2, nullptr, 0,       -1 },
        { nullptr, input_arr2, nullptr, ARR_LEN, -1 },
        { nullptr, input_arr2, &output, 0,       -1 },
        { nullptr, input_arr2, &output, ARR_LEN, -1 },
        { input_arr1, nullptr, nullptr, 0,       -1 },
        { input_arr1, nullptr, nullptr, ARR_LEN, -1 },
        { input_arr1, nullptr, &output, 0,       -1 },
        { input_arr1, nullptr, &output, ARR_LEN, -1 },
        { input_arr1, input_arr2, nullptr, 0,       -1 },
        { input_arr1, input_arr2, nullptr, ARR_LEN, -1 },
        { input_arr1, input_arr2, &output, 0,       -1 }
    };

    for (const auto &tc : invalid_cases) {
        int32_t ret = qhblas_hvx_w_vector_dot_aw(
            tc.input_arr1,
            tc.input_arr2,
            tc.output,
            tc.length);
        
        EXPECT_EQ(ret, tc.expect_res)
            << "Failed for combination: "
            << "in1=" << static_cast<const void*>(tc.input_arr1)
            << ", in2=" << static_cast<const void*>(tc.input_arr2)
            << ", out=" << static_cast<const void*>(tc.output)
            << ", len=" << tc.length;
    }
}

/* -------------------------------------------------------------------------- */
/* Valid‑input test                                                           */
/* -------------------------------------------------------------------------- */
TEST_F(WVectorDotAwTest, ValidInput) {
    int32_t ret = qhblas_hvx_w_vector_dot_aw(
        input_arr1,
        input_arr2,
        &output,
        ARR_LEN);
    EXPECT_EQ(ret, 0) << "Function should succeed for valid inputs";

    EXPECT_EQ(output, ref_output)
        << "Output mismatch: expected " << ref_output
        << ", got " << output;
}

int main(int argc, char **argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() { return 0; }
#endif
