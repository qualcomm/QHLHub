#if RUN_ON_HVX == 1
int main() { return 0; }
#else
#include <gtest/gtest.h>
#include <cstdlib>
#include <cstdint>
#include <hexagon_protos.h>

#ifdef __cplusplus
extern "C" {
#endif
#include "qhmath.h"
#include "qhblas.h"
#include "qhblas_test.h"
#include "qhblas_internal.h"
#ifdef __cplusplus
}
#endif

#undef MATRIX_N
#define MATRIX_N 3

#undef TOL
#define TOL 1073741824   // representing 1.0 in Q30

// Global buffers (same as original C harness)
range_uint16_t ranges0[] = {
    {static_cast<uint16_t>INT16_MIN, static_cast<uint16_t>(-1000)},
    {static_cast<uint16_t>(-1000), static_cast<uint16_t>(-100)},
    {static_cast<uint16_t>(-100), static_cast<uint16_t>(100)},
    {static_cast<uint16_t>(100), static_cast<uint16_t>(1000)},
    {static_cast<uint16_t>(1000), static_cast<uint16_t>(INT16_MAX)}
};

int16_t input_data[MATRIX_N * MATRIX_N];
int32_t output_data[MATRIX_N * MATRIX_N];
int32_t check_data[MATRIX_N * MATRIX_N];
int32_t number_of_errors;
int32_t check_flag;
int32_t w;
int32_t total_number_of_errors;
int32_t number_singular;

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range_uint16_t))

// Test fixture
class MatrixInverse3x3AhTest : public ::testing::Test {
protected:
    void SetUp() override {
        total_number_of_errors = 0;
        number_singular = 0;
        w = 0;
    }
};

// Randomized matrix inverse accuracy test
TEST_F(MatrixInverse3x3AhTest, RandomMatricesAccuracy) {
    for (w = 0; w < NUMBER_OF_MATRIX_ITERATIONS; w++) {
        // initialize matrix contents
        TEST_AH3_INIT_INPUT(0, MATRIX_N * MATRIX_N);

        check_flag = __qhblas_matrix_inverse3x3_ah(input_data, output_data);

        if (check_flag == 0) {
            MATRIX_MULTIPLY(input_data, output_data, check_data, MATRIX_N);

            VALIDATE_MATRIX_INVERSE_H(check_data, MATRIX_N, TOL);

            total_number_of_errors += number_of_errors;
        } else {
            number_singular++;
        }
    }

    // If no singular matrices were found, explicitly test one
    if (number_singular == 0) {
        w++;
        for (int32_t i = 0; i < MATRIX_N * MATRIX_N; i++) {
            input_data[i] = static_cast<int16_t>(0.5 * 32768);
        }
        if (__qhblas_matrix_inverse3x3_ah(input_data, output_data) == -1) {
            number_singular++;
        }
    }

    // Assertions
    EXPECT_EQ(total_number_of_errors, 0)
        << "Matrix inverse accuracy failed with " << total_number_of_errors << " errors";
    EXPECT_GE(number_singular, 1)
        << "Expected at least one singular matrix detection";
}

// Stand-alone main (optional if you link with gtest_main)
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#endif // RUN_ON_HVX == 1
