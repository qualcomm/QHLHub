/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_ah_vector_add_ab.c

@brief
    HVX function that calculates element-wise sum of two 8-bit input vectors
    and stores the result in the 16-bit output vector.

    Function prototype
        int32_t qhblas_hvx_ah_vector_add_ab(int8_t *input_1, int8_t *input_2,
                                            int16_t *output, uint32_t size);

=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

int32_t qhblas_hvx_ah_vector_add_ab(
    int8_t *restrict input_1,
    int8_t *restrict input_2,
    int16_t *restrict output,
    uint32_t size)
{
    if ((input_1 == NULL) || (input_2 == NULL)
        || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr1 = (HVX_Vector *) input_1;
    HVX_Vector *iptr2 = (HVX_Vector *) input_2;
    HVX_Vector *optr = (HVX_Vector *) output;
    HVX_Vector sline1p, sline1c, sline1, sline2p, sline2c, sline2;
    HVX_VectorPair dout, dline1, dline2;
    int32_t block, l2fetch_block;
    int32_t leftover = size & (VLEN-1);
    int32_t vectors_in_rounddown = size / VLEN;
    int32_t leftover_size = leftover * sizeof(int8_t);
    int32_t leftover_out_size = leftover * sizeof(int16_t);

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

            dline1 = Q6_Wh_vsxt_Vb(sline1);
            dline2 = Q6_Wh_vsxt_Vb(sline2);
            dout = Q6_Wh_vadd_WhWh(dline1, dline2);
            dout = Q6_W_vshuff_VVR(Q6_V_hi_W(dout), Q6_V_lo_W(dout), -2);

            vmemu(optr++) = Q6_V_lo_W(dout);
            vmemu(optr++) = Q6_V_hi_W(dout);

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

        dline1 = Q6_Wh_vsxt_Vb(sline1);
        dline2 = Q6_Wh_vsxt_Vb(sline2);
        dout = Q6_Wh_vadd_WhWh(dline1, dline2);
        dout = Q6_W_vshuff_VVR(Q6_V_hi_W(dout), Q6_V_lo_W(dout), -2);

        vmemu(optr++) = Q6_V_lo_W(dout);
        vmemu(optr++) = Q6_V_hi_W(dout);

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

        dline1 = Q6_Wh_vsxt_Vb(sline1);
        dline2 = Q6_Wh_vsxt_Vb(sline2);
        dout = Q6_Wh_vadd_WhWh(dline1, dline2);
        dout = Q6_W_vshuff_VVR(Q6_V_hi_W(dout), Q6_V_lo_W(dout), -2);
        vstdu_variable(optr, leftover_out_size, dout);
    }

    return 0;
}
