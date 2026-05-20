/**=============================================================================
@file
    kernel_test.cpp

@brief
    Template for a Google Test accuracy test for a new qhmath_hvx function.
    The template is for a HVX kernel - similar analogy applies towards scalar implementation
    Copy to scalar/tests/<library>/test_<name>_<type>.cpp and adapt.

Copyright (c) Qualcomm Technologies, Inc.
All Rights Reserved.Confidential and Proprietary - Qualcomm Technologies, Inc.
=============================================================================**/

// ---------------------------------------------------------------------------
// STEP 1: Includes.
//   gtest/gtest.h  - Google Test framework (linked by the build system).
//   Your library header exposes the function under test.
// ---------------------------------------------------------------------------
#include <gtest/gtest.h>
#include <cmath>       // std::isnan, std::isinf, std::fabs
#include <cstdint>     // uint32_t

#define SIZE 1024
// Include with your actual library header files. Make sure your function prototype sits in the respective header.
// int32_t qhmath_hvx_example_af_ref(float *input, float *output, int size);
//
// ---------------------------------------------------------------------------
// STEP 2: Allocate & initialize the input/output buffers, and other parameters required.
//         Make sure the buffers are 8-byte aligned for scalar core and 128-bytes aligned for the HVX. Use either of the below ways -
//         __attribute__ ((__aligned__(128))) float input[SIZE];
//         __attribute__ ((__aligned__(128))) float output[SIZE];
//
//         Note: Use 8-byte aligned buffers for scalar core (instead of 128-byte alignment on HVX)
// ---------------------------------------------------------------------------
// STEP 3: Write the C Reference to generate the expected outputs for comparison
//         int32_t qhmath_hvx_example_af(float *input, float *output, int size)
           {
               //Include your actual implementation.               
           }
//-----------------------------------------------------------------------------
// STEP 3: Write the invalid input tests
//         Cover all relevant categories:
//          - NULL values
//          - Zero and negative zero
//          - Boundary / domain-limit values
//          - IEEE 754 special values: NAN, INFINITY, -INFINITY
//
//	       TEST(Exp10Ahf, InvalidInputs)
//	       {
//	           EXPECT_EQ(qhmath_hvx_example_af(input_arr, output, 0), -1);
//	           EXPECT_EQ(qhmath_hvx_example_af(input_arr, NULL, ARR_LEN), -1);
//	           EXPECT_EQ(qhmath_hvx_example_af(input_arr, NULL, 0), -1);
//	           EXPECT_EQ(qhmath_hvx_example_af(NULL, output, ARR_LEN), -1);
//	           EXPECT_EQ(qhmath_hvx_example_af(NULL, output, 0), -1);
//	           EXPECT_EQ(qhmath_hvx_example_af(NULL, NULL, ARR_LEN), -1);
//	           EXPECT_EQ(qhmath_hvx_example_af(NULL, NULL, 0), -1);
//	       }
//
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
// STEP 3:  Call the DSP kernel implementation and populate the output buffer(s) 
//          Verify the output elementwise against reference output. Refer to below template (for 32-bit float outputs) - similar APIs  
//          can be extended for other datatypes as well
//
//          TEST(Exp10Ahf, Accuracy)
//          {
//              EXPECT_EQ(qhmath_hvx_example_af(input_arr, output, size), 0);
//              for (int i = 0; i < size; i++
//              {
//                  EXPECT_FLOAT_EQ(output[i], ref_output[i])
//              }
//          }
//
// ---------------------------------------------------------------------------
// main() is provided by the gtest_main library linked in CMakeLists.txt.
// ---------------------------------------------------------------------------
