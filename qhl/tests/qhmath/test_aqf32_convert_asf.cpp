#if RUN_ON_HVX == 1

/**
 * GoogleTest version of legacy test_aqf32_convert_asf.c
 * Exact behavior mirrored:
 *  - Generate arg[j++] = (i << 8) ^ (0xffff & rand());
 *  - Convert float -> qf32 -> float
 *  - Count mismatches where (arg[j] - test_dat[j]) >= 1  (not fabs)
 *  - Print PASS/FAIL like the original; fail the test if any mismatches
 */
#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68) && (__HEXAGON_ARCH__ < 79)

#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstdint>

// Use C headers/ABI for the Hexagon SDK APIs
extern "C" {
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
}

#define SIZE (65536 + 100)   // matches legacy file
#define IN_TYPE  float
#define OUT_TYPE float

// Round up n to next multiple of 'alignment' (alignment is power of two)
static inline size_t PadToAlignment(size_t n, size_t alignment) {
    return (n + alignment - 1) / alignment * alignment;
}

class Aqf32ConvertAsfTest : public ::testing::Test {
protected:
    IN_TYPE*  arg_      = nullptr;
    OUT_TYPE* test_dat_ = nullptr;
    qf32_t*   qf_test_  = nullptr;

    void SetUp() override {
        const size_t alignment = 128;

        // Padded sizes to satisfy C11 aligned_alloc requirement:
        const size_t bytes_arg   = sizeof(IN_TYPE)  * SIZE;
        const size_t bytes_test  = sizeof(OUT_TYPE) * SIZE;
        const size_t bytes_qf32  = sizeof(qf32_t)   * SIZE;

        const size_t padded_arg  = PadToAlignment(bytes_arg,  alignment);
        const size_t padded_test = PadToAlignment(bytes_test, alignment);
        const size_t padded_qf32 = PadToAlignment(bytes_qf32, alignment);

        // Use global ::aligned_alloc provided by <stdlib.h> in this toolchain
        arg_      = static_cast<IN_TYPE* >( ::aligned_alloc(alignment, padded_arg)  );
        test_dat_ = static_cast<OUT_TYPE*>( ::aligned_alloc(alignment, padded_test) );
        qf_test_  = static_cast<qf32_t*  >( ::aligned_alloc(alignment, padded_qf32) );

        ASSERT_NE(arg_,      nullptr);
        ASSERT_NE(test_dat_, nullptr);
        ASSERT_NE(qf_test_,  nullptr);

        // Populate exactly as the C test does: arg[j++] = (i << 8) ^ (0xffff & rand())
        for (int j = 0, i = 0; i < SIZE; ++i) {
            arg_[j++] = static_cast<IN_TYPE>((i << 8) ^ (0xffff & rand()));
        }
    }

    void TearDown() override {
        free(arg_);
        free(test_dat_);
        free(qf_test_);
    }
};

TEST_F(Aqf32ConvertAsfTest, RoundTripExactLegacyBehavior) {
    // float -> qf32
    qhmath_hvx_aqf32_convert_asf(arg_, qf_test_, SIZE);
    // qf32 -> float
    qhmath_hvx_asf_convert_aqf32(qf_test_, test_dat_, SIZE);

    int err_cnt = 0;
    for (int j = 0; j < SIZE; ++j) {
        // Same (non-abs) mismatch condition as legacy:
        // if ((arg[j] - test_dat[j]) >= 1) ...
        if ((arg_[j] - test_dat_[j]) >= 1) {
            std::printf("mismatch at %d: Actual = %f and calculated = %f\n",
                        j, static_cast<double>(arg_[j]), static_cast<double>(test_dat_[j]));
            ++err_cnt;
        }
    }

    if (err_cnt > 0) {
        std::printf("Conversion: float -> qf32 mismatches with reference implementation, FAIL!\n");
        std::printf("Conversion: qf32 -> float mismatches with reference implementation, FAIL!\n");
        FAIL() << "Legacy mismatch count: " << err_cnt;
    } else {
        std::printf("Conversion: float -> qf32 matches with reference implementation, PASS!\n");
        std::printf("Conversion: qf32 -> float matches with reference implementation, PASS!\n");
        SUCCEED();
    }
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#else
// Non-HVX builds/hosts: compile a trivial main that skips tests.
int main() { return 0; }
#endif
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
