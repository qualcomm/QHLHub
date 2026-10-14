/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_vector_div_af.c

@brief
    HVX function that calculates element-wise division of two 32-bit float
    input vectors and stores the result in the output vector.

    Function prototype
        int32_t qhblas_hvx_vector_div_af(float *restrict input_1,
                                          float *restrict input_2,
                                          float *restrict output,
                                          uint32_t size);

    Reference C code

        for (i = 0; i < size; i++)
            output[i] = input_1[i] / input_2[i];

    Elements of input_2 must be non-zero.

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>
#include "qhblas_hvx.h"
#include "hvx_sf_math.h"

int32_t qhblas_hvx_vector_div_af(
    float *restrict input_1,
    float *restrict input_2,
    float *restrict output,
    uint32_t size)
{
    if ((input_1 == NULL) || (input_2 == NULL)
        || (output == NULL) || (size == 0))
    {
        return -1;
    }

    const uint32_t stride = VLEN / (uint32_t)sizeof(float);
    uint32_t i = 0;

    for (; i + stride <= size; i += stride)
    {
        HVX_Vector a = *(const HVX_UVector *)(input_1 + i);
        HVX_Vector b = *(const HVX_UVector *)(input_2 + i);
        *(HVX_UVector *)(output + i) = hvx_sf_div(a, b);
    }

    if (i < size)
    {
        uint32_t tail_bytes = (size - i) * (uint32_t)sizeof(float);
        HVX_Vector a = hvx_vload_partial(input_1 + i, tail_bytes);
        /* Pad the unused divisor lanes with 1.0 so they stay finite. */
        qhl_hvx_vector_array b;
        b.vector = hvx_sf_splat(1.0f);
        memcpy(b.float32_array, input_2 + i, tail_bytes);
        vstu_variable(output + i, tail_bytes, hvx_sf_div(a, b.vector));
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
