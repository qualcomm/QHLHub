/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_hf_vector_norm_ahf.c

@brief
    HVX function that calculates norm of two input 16-bit float vectors.

    Function prototype
        int32_t qhblas_hvx_hf_vector_norm_ahf(__fp16 *input, __fp16 *output,
                                           uint32_t size);

=============================================================================**/

#if __HVX_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79

#include <stddef.h>
#include "hvx_internal.h"
#include "qhblas_hvx.h"
#include "qhmath.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

int32_t qhblas_hvx_hf_vector_norm_ahf(
    __fp16 *restrict input,
    __fp16 *restrict output,
    uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr = (HVX_Vector *) input;
    HVX_Vector sline1p, sline1c, sline1;
    HVX_Vector sout, smpy, zero;
    __fp16 __attribute__((aligned(VLEN))) tmp_buf[64];
    __fp16 out;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 63;
    int32_t vectors_in_rounddown = size / 64;
    int32_t leftover_size = leftover * sizeof(__fp16);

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

            smpy = Q6_Vqf16_vmpy_VhfVhf(sline1, sline1);
            sout = Q6_Vqf16_vadd_Vqf16Vqf16(sout, smpy);

            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr, VLEN) && leftover == 0 ? sline1p : *iptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        smpy = Q6_Vqf16_vmpy_VhfVhf(sline1, sline1);
        sout = Q6_Vqf16_vadd_Vqf16Vqf16(sout, smpy);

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

        smpy = Q6_Vqf16_vmpy_VhfVhf(sline1, sline1);
        sout = Q6_Vqf16_vadd_Vqf16Vqf16(sout, smpy);
    }

    for (int32_t i = 64; i >= 2; i >>= 1)
    {
        sout = Q6_Vqf16_vadd_Vqf16Vqf16(sout, Q6_V_vlalign_VVR(sout, zero, i));
    }

    sout = Q6_Vhf_equals_Vqf16(sout);
    *(HVX_Vector *) tmp_buf = sout;

    out = tmp_buf[63];
    out = (__fp16)qhmath_sqrt_f((float)out);
    *output = out;
    return 0;
}

#endif /* __HVX_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79 */
