/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_qf32_vector_dot_aqf32.c

@brief
    HVX function that calculates dot product of two input 32-bit qfloat vectors.

    Function prototype
        int32_t qhblas_hvx_qf32_vector_dot_aqf32(qf32_t *input_1, qf32_t *input_2,
                                          qf32_t *output, uint32_t size);

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>
#include "hvx_internal.h"
#include "qhblas_hvx.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

int32_t qhblas_hvx_qf32_vector_dot_aqf32(
    qf32_t *restrict input_1,
    qf32_t *restrict input_2,
    qf32_t *restrict output,
    uint32_t size)
{
    if ((input_1 == NULL) || (input_2 == NULL)
        || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr1 = (HVX_Vector *) input_1;
    HVX_Vector *iptr2 = (HVX_Vector *) input_2;
    HVX_Vector sline1p, sline1c, sline1, sline2p, sline2c, sline2;
    HVX_Vector smpy, zero;
    qhl_hvx_vector_array sout;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 31;
    int32_t vectors_in_rounddown = size / 32;
    int32_t leftover_size = leftover * sizeof(qf32_t);

    sline1p = *iptr1++;
    sline2p = *iptr2++;
    sout.vector = Q6_V_vzero();
    zero = Q6_V_vzero();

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

            smpy = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
            sout.vector = Q6_Vqf32_vadd_Vqf32Vqf32(sout.vector, smpy);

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

        smpy = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
        sout.vector = Q6_Vqf32_vadd_Vqf32Vqf32(sout.vector, smpy);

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

        // Fill unused data with zeros.
        sline1 = Q6_V_valign_VVR(sline1, zero, leftover_size);
        sline2 = Q6_V_valign_VVR(sline2, zero, leftover_size);

        smpy = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
        sout.vector = Q6_Vqf32_vadd_Vqf32Vqf32(sout.vector, smpy);
    }

    for (int32_t i = 64; i >= 4; i >>= 1)
    {
        // Shift an sf copy since v79+ does not preserve qf32 values across lane shifts.
        sout.vector = Q6_Vqf32_vadd_Vqf32Vsf(sout.vector,
                Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sout.vector), zero, i));
    }

    *output = sout.qf32_array[31];
    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
