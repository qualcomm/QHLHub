/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_matrix_vector_mpy_ab.c

@brief
    HVX function that calculates product of 8-bit input matrix and 8-bit input 
    vector and stores the result in the 8-bit output vector.

    Function prototype
        int32_t qhblas_hvx_matrix_vector_mpy_ab(int8_t *input_matrix,
                                                   int8_t *input_vector,
                                                   int8_t *output, 
                                                   uint32_t m,
                                                   uint32_t n)

=============================================================================**/

#include <stddef.h>
#include <stdio.h>
#include "hvx_internal.h"

#define BLOCK_SIZE (8 * 1024 / VLEN) // vector chunks
#define L2FETCH_AHEAD (BLOCK_SIZE)

int32_t qhblas_hvx_matrix_vector_mpy_ab(int8_t *restrict input_matrix,
                                           int8_t *restrict input_vector,
                                           int8_t *restrict output, 
                                           uint32_t m, 
                                           uint32_t n)
{
    if (input_matrix == 0 || input_vector == 0 || output == 0 || m == 0 || n == 0)
    {
        return -1;
    }

    for (uint32_t i = 0; i < n; i++)
    {
        int8_t *row_address = input_matrix + (i * m);
        HVX_Vector *iptr1 = (HVX_Vector *)(row_address); // take i-th row
        HVX_Vector *iptr2 = (HVX_Vector *)input_vector;
        HVX_Vector sline1p, sline1c, sline1, sline2p, sline2c, sline2;
        HVX_Vector sout, zero;
        HVX_VectorPair dout;
        int32_t block, l2fetch_block;
        int32_t leftover = m & (VLEN-1);
        int32_t vectors_in_rounddown = m / VLEN;
        int32_t leftover_size = leftover * sizeof(int8_t);

        sline1p = *iptr1++;
        sline2p = *iptr2++;

        dout = Q6_W_vzero();
        sout = Q6_V_vzero();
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

                dout = Q6_Wh_vmpyacc_WhVbVb(dout, sline1, sline2);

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

            dout = Q6_Wh_vmpyacc_WhVbVb(dout, sline1, sline2);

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
            sline1 = Q6_V_valign_VVR(sline1, zero, leftover_size);
            sline2 = Q6_V_valign_VVR(sline2, zero, leftover_size);

            dout = Q6_Wh_vmpyacc_WhVbVb(dout, sline1, sline2);
        }

        sout = Q6_Vh_vadd_VhVh(Q6_V_lo_W(dout), Q6_V_hi_W(dout));

        for (int32_t r = 64; r >= 2; r >>= 1)
        {
            sout = Q6_Vh_vadd_VhVh(sout, Q6_V_vlalign_VVR(sout, zero, r));
        }

        int16_t result = ((int16_t *)&sout)[63];
        output[i] = (int8_t)((result >> 7) & 0xFF);
    }

    return 0;
}
