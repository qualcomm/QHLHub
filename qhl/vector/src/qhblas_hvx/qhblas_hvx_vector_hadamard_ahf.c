/**========================================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_vector_hadamard_ahf.c

@brief
    HVX function that calculates the Hadamard Product, i.e element wise multiplication of
    two 16-bit float input vectors and stores the result in the 16-bit float output vector.

    Function prototype
        int32_t qhblas_hvx_vector_hadamard_ahf(__fp16 *input_1,
                                              __fp16 *input_2,
                                              __fp16 *output,
                                              uint32_t size);

========================================================================================**/

#if __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79

#include <stddef.h>
#include "qhblas_hvx.h"
#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

int32_t qhblas_hvx_vector_hadamard_ahf(
    __fp16 *restrict input_1,
    __fp16 *restrict input_2,
    __fp16 *restrict output,
    uint32_t size)
{
    if ((input_1 == NULL) || (input_2 == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr1 = (HVX_Vector *) input_1;
    HVX_Vector *iptr2 = (HVX_Vector *) input_2;
    HVX_Vector *optr = (HVX_Vector *) output;
    HVX_Vector sline1p, sline1c, sline1;
    HVX_Vector sline2p, sline2c, sline2;
    HVX_Vector sout;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 63;
    int32_t vectors_in_rounddown = size / 64;
    int32_t leftover_size = leftover * sizeof(__fp16);

    sline1p = *iptr1++;
    sline2p = *iptr2++;

    for (int32_t i = vectors_in_rounddown - 1; i > 0; i -= BLOCK_SIZE)
    {
        block = Q6_R_min_RR(i, BLOCK_SIZE);
        l2fetch_block = Q6_R_min_RR(i - L2FETCH_AHEAD, BLOCK_SIZE);

        if (l2fetch_block > 0)
        {
            l2fetch(iptr1 + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
            l2fetch(iptr2 + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
        }

        for (int32_t j = 0; j < block; ++j)
        {
            sline1c = *iptr1++;
            sline2c = *iptr2++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
            sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);

            sline1 = Q6_Vqf16_vadd_VhfVhf(sline1, Q6_V_vzero());
            sline2 = Q6_Vqf16_vadd_VhfVhf(sline2, Q6_V_vzero());
            sout = Q6_Vqf16_vmpy_Vqf16Vqf16(sline1, sline2);
            sout = Q6_Vhf_equals_Vqf16(sout);
            vmemu(optr++) = sout;

            sline1p = sline1c;
            sline2p = sline2c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr1, VLEN) && leftover == 0 ? sline1p : *iptr1++;
        sline2c = is_aligned(iptr2, VLEN) && leftover == 0 ? sline2p : *iptr2++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);

        sline1 = Q6_Vqf16_vadd_VhfVhf(sline1, Q6_V_vzero());
        sline2 = Q6_Vqf16_vadd_VhfVhf(sline2, Q6_V_vzero());
        sout = Q6_Vqf16_vmpy_Vqf16Vqf16(sline1, sline2);
        sout = Q6_Vhf_equals_Vqf16(sout);
        vmemu(optr++) = sout;

        sline1p = sline1c;
        sline2p = sline2c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr1, leftover_size, VLEN)
                   ? sline1p
                   : *iptr1++);
        sline2c = (is_in_one_chunk(iptr2, leftover_size, VLEN)
                   ? sline2p
                   : *iptr2++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);

        sline1 = Q6_Vqf16_vadd_VhfVhf(sline1, Q6_V_vzero());
        sline2 = Q6_Vqf16_vadd_VhfVhf(sline2, Q6_V_vzero());
        sout = Q6_Vqf16_vmpy_Vqf16Vqf16(sline1, sline2);
        sout = Q6_Vhf_equals_Vqf16(sout);
        vstu_variable(optr, leftover_size, sout);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79 */
