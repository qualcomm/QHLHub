/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_f_vector_norm_af.c

@brief
    HVX function that calculates norm of two input 32-bit float vectors.

    Function prototype
        int32_t qhblas_hvx_f_vector_norm_af(float *input, float *output,
                                           uint32_t size);

=============================================================================**/

#if __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79

#include <stddef.h>
#include "hvx_internal.h"
#include "qhmath.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

int32_t qhblas_hvx_f_vector_norm_af(
    float *restrict input,
    float *restrict output,
    uint32_t size)
{
    if ((input == NULL)
        || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr = (HVX_Vector *) input;
    HVX_Vector sline1p, sline1c, sline1;
    HVX_Vector sout, smpy, zero;
    float __attribute__((aligned(VLEN))) tmp_buf[32];
    int32_t block, l2fetch_block;
    int32_t leftover = size & 31;
    int32_t vectors_in_rounddown = size / 32;
    int32_t leftover_size = leftover * sizeof(float);

    sline1p = *iptr++;
    sout = Q6_V_vzero();
    zero = Q6_V_vzero();

    for (int32_t i = vectors_in_rounddown - 1; i > 0; i -= BLOCK_SIZE)
    {
        block = Q6_R_min_RR(i, BLOCK_SIZE);
        l2fetch_block = Q6_R_min_RR(i - L2FETCH_AHEAD, BLOCK_SIZE);

        if (l2fetch_block > 0)
        {
            l2fetch(iptr + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
        }

        for (int32_t j = 0; j < block; ++j)
        {
            sline1c = *iptr++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

            smpy = Q6_Vqf32_vmpy_VsfVsf(sline1, sline1);
            sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, smpy);

            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr, VLEN) && leftover == 0 ? sline1p : *iptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        smpy = Q6_Vqf32_vmpy_VsfVsf(sline1, sline1);
        sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, smpy);

        sline1p = sline1c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr, leftover_size, VLEN)
                   ? sline1p
                   : *iptr++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        // Fill unused data with zeros.
        sline1 = Q6_V_valign_VVR(sline1, zero, leftover_size);

        smpy = Q6_Vqf32_vmpy_VsfVsf(sline1, sline1);
        sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, smpy);
    }

    for (int32_t i = 64; i >= 4; i >>= 1)
    {
        sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, Q6_V_vlalign_VVR(sout, zero, i));
    }

    sout = Q6_Vsf_equals_Vqf32(sout);
    *(HVX_Vector *) tmp_buf = sout;
    *output = qhmath_sqrt_f(tmp_buf[31]);
    return 0;
}

#endif /* __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79 */
