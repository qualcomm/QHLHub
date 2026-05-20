/**=============================================================================
@file
    kernel_hvx.c

@brief
    Template for an HVX (vector) implementation of a new qhmath_hvx function
    targeting Hexagon v68 and above.

    Function prototype:
    int32_t qhmath_hvx_example_af(float *input, float *output, uint32_t size);

    Reference C code (scalar equivalent):
    for (uint32_t i = 0; i < size; i++) output[i] = input[i] * input[i];

Copyright (c) Qualcomm Technologies, Inc.
All Rights Reserved.Confidential and Proprietary - Qualcomm Technologies, Inc.
=============================================================================**/

// ---------------------------------------------------------------------------
// STEP 1: Includes.
//   hexagon_protos.h     - core Hexagon built-in functions
//   hvx_hexagon_protos.h - HVX intrinsics (HVX_Vector, vmem, etc.)
// ---------------------------------------------------------------------------
#include <hexagon_protos.h>
#include <hvx_hexagon_protos.h>
#include <stdint.h>

// Replace with your actual HVX library header.
#include "qhmath_hvx.h"

// ---------------------------------------------------------------------------
// STEP 2: Constants.
//
//   HVX on v68+ processes 128 bytes (32 x float32) per HVX_Vector.
// ---------------------------------------------------------------------------
#define HVX_VECTOR_SIZE_BYTES 128
#define FLOATS_PER_VECTOR     (HVX_VECTOR_SIZE_BYTES / sizeof(float))  

// ---------------------------------------------------------------------------
// STEP 3: Implement the function.
//
//   The typical HVX array-function structure:
//     1. Validate inputs (NULL, size == 0).
//     2. Process full 64-byte HVX vectors in a loop.
//     3. Handle the tail (size % FLOATS_PER_VECTOR remaining elements)
//        with a scalar fallback loop.
//
//   Key intrinsics used here:
//     HVX_Vector Q6_Vsf_equals_Vsf(HVX_Vector v) - copy vector
//     Q6_Vsf_vmpy_VsfVsf(a, b)                   - elementwise float multiply
//     vmem(ptr + 0:0)                             - aligned 64-byte load
//     vmem(ptr + 0:0) = v                         - aligned 64-byte store
// ---------------------------------------------------------------------------
int32_t qhmath_hvx_example_af(float *input, float *output, uint32_t size)
{
    // Step 1: Validate inputs.
    if (input == NULL || output == NULL || size == 0) {
        return -1;
    }

    uint32_t vectors    = size / FLOATS_PER_VECTOR;
    uint32_t tail       = size % FLOATS_PER_VECTOR;
    float   *in_ptr     = input;
    float   *out_ptr    = output;

    // Step 2: Process full HVX vectors.
    // NOTE: vmem loads/stores require 128-byte alignment. If your caller
    //       cannot guarantee alignment, use vmemu (unaligned) instead.
    for (uint32_t i = 0; i < vectors; i++) {
        HVX_Vector vin  = vmem(in_ptr + 0:0);
        HVX_Vector vout = Q6_Vsf_vmpy_VsfVsf(vin, vin);  // x * x
        vmem(out_ptr + 0:0) = vout;
        in_ptr  += FLOATS_PER_VECTOR;
        out_ptr += FLOATS_PER_VECTOR;
    }

    // Step 3: Scalar tail loop for remaining elements.
    for (uint32_t i = 0; i < tail; i++) {
        out_ptr[i] = in_ptr[i] * in_ptr[i];
    }

    return 0;
}

// ---------------------------------------------------------------------------
// NOTES FOR CONTRIBUTORS
// Architecture guard:
//   If your implementation requires v73+ features, add an architecture check:
//   #if __HEXAGON_ARCH__ < 73
//   #error "This implementation requires Hexagon v73 or later"
//   #endif
//
// Testing:
//   Write a corresponding accuracy test in vector/tests/<library>_hvx/ and
//   register the kernel in scripts/dictionary_kernels.py with the vector
//   accuracy and benchmark fields populated.
// ---------------------------------------------------------------------------
