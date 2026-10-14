/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_matrix_vector_mpy_aqf32.c

@brief
    HVX function that calculates product of 32-bit qfloat input matrix and 32-bit
    qfloat input vector and stores the result in the 32-bit qfloat output vector.

    Function prototype
        int32_t qhblas_matrix_vector_mpy_vqf32(qf32_t *input_matrix,
                                                     qf32_t *input_vector,
                                                     qf32_t *output,
                                                     uint32_t m,
                                                     uint32_t n)


=============================================================================**/

#if __HVX_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79

#include <stddef.h>
#include "qhblas_hvx.h"
#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

int32_t qhblas_hvx_matrix_vector_mpy_aqf32(qf32_t *restrict input_matrix,
                                             qf32_t *restrict input_vector,
                                             qf32_t *restrict output,
                                             uint32_t m,
                                             uint32_t n)
{
    if (input_matrix == 0 || input_vector == 0 || output == 0 || m == 0 || n == 0)
    {
        return -1;
    }

    for (uint32_t i = 0; i < n; i++)
    {
        qf32_t* row_address = input_matrix + (i * m);
        HVX_Vector *iptr1 = (HVX_Vector *)(row_address); // take i-th row
        HVX_Vector *iptr2 = (HVX_Vector *)input_vector;
        HVX_Vector sline1p, sline1c, sline1, sline2p, sline2c, sline2;
        HVX_Vector smpy, zero;
        qhl_hvx_vector_array sout;
        int32_t block, l2fetch_block;
        int32_t leftover = m & 31;
        int32_t vectors_in_rounddown = m / 32;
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
                sline1 = Q6_V_valign_VVR(sline1c, sline1p, (uint32_t)row_address);
                sline2 = Q6_V_valign_VVR(sline2c, sline2p, (uint32_t)input_vector);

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
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (uint32_t)row_address);
            sline2 = Q6_V_valign_VVR(sline2c, sline2p, (uint32_t)input_vector);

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
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (uint32_t)row_address);
            sline2 = Q6_V_valign_VVR(sline2c, sline2p, (uint32_t)input_vector);

            // Fill unused data with zeros.
            sline1 = Q6_V_valign_VVR(sline1, zero, leftover_size);
            sline2 = Q6_V_valign_VVR(sline2, zero, leftover_size);

            smpy = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
            sout.vector = Q6_Vqf32_vadd_Vqf32Vqf32(sout.vector, smpy);
        }

        for (int32_t r = 64; r >= 4; r >>= 1)
        {
            sout.vector = Q6_Vqf32_vadd_Vqf32Vqf32(sout.vector, Q6_V_vlalign_VVR(sout.vector, zero, r));
        }

        output[i] = sout.qf32_array[31];
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79 */
