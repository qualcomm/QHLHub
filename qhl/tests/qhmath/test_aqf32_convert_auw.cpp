#if RUN_ON_HVX == 1

/**
 * GoogleTest version of legacy test_aqf32_convert_auw.c
 * Exact behavior mirrored:
 *  - Generate arg[j++] = (i << 8) ^ (0xffff & rand());
 *  - Convert uint32 -> qf32 using ref and intrinsic
 *  - Compare qhmath_hvx_cmp_qf32(...) against threshold 23.0
 *  - Print PASS/FAIL like the original; fail the test if threshold not met
 */
#if defined(__HEXAGON_ARCH__) && (__HEXAGON_ARCH__ >= 68) && (__HEXAGON_ARCH__ < 79)

#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <stdlib.h>  // for global ::aligned_alloc

extern "C" {
#include "hexagon_protos.h"
#include "hexagon_types.h"
#include "qhmath_hvx.h"
#include "qhmath_hvx_cvt.h"
}

#define SIZE (65536 + 100)
#define IN_TYPE  uint32_t

static inline size_t PadToAlignment(size_t n, size_t alignment) {
    return (n + alignment - 1) / alignment * alignment;
}

class Aqf32ConvertAuwTest : public ::testing::Test {
protected:
    IN_TYPE* arg_ = nullptr;
    qf32_t*  qf_ref_ = nullptr;
    qf32_t*  qf_test_ = nullptr;

    void SetUp() override {
        const size_t alignment = 128;
        const size_t b_arg  = PadToAlignment(sizeof(IN_TYPE) * SIZE, alignment);
        const size_t b_qf32 = PadToAlignment(sizeof(qf32_t)   * SIZE, alignment);

        arg_    = static_cast<IN_TYPE*>(::aligned_alloc(alignment, b_arg));
        qf_ref_ = static_cast<qf32_t*>( ::aligned_alloc(alignment, b_qf32));
        qf_test_= static_cast<qf32_t*>( ::aligned_alloc(alignment, b_qf32));

        ASSERT_NE(arg_, nullptr);
        ASSERT_NE(qf_ref_, nullptr);
        ASSERT_NE(qf_test_, nullptr);

        for (int j = 0, i = 0; i < SIZE; ++i) {
            arg_[j++] = static_cast<IN_TYPE>((i << 8) ^ (0xffff & rand()));  // legacy pattern
        }
    }

    void TearDown() override {
        free(arg_);
        free(qf_ref_);
        free(qf_test_);
    }
};

TEST_F(Aqf32ConvertAuwTest, RoundTripMatchesReferenceThreshold) {
    // uint32 -> qf32 (reference and intrinsic)
    qhmath_hvx_aqf32_convert_auw_ref(arg_, qf_ref_, SIZE);
    qhmath_hvx_aqf32_convert_auw(arg_, qf_test_, SIZE);

    double similarity = qhmath_hvx_cmp_qf32(qf_ref_, qf_test_, SIZE);
    if (similarity < 23.0) {
        std::printf("Conversion: uint32 -> qf32 mismatches with reference implementation, FAIL!\n");
        FAIL() << "Similarity " << similarity << " < 23.0";
    } else {
        std::printf("Conversion: uint32 -> qf32 matches with reference implementation, PASS!\n");
        SUCCEED();
    }
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}

#else
int main() { return 0; }
#endif
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
