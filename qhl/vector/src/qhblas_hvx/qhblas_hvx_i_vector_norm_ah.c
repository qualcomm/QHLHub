/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_i_vector_norm_ah.c

@brief
    HVX function that calculates norm of two input 16-bit vectors.

    Function prototype
        int32_t qhblas_hvx_i_vector_norm_ah(int16_t *input int64_t *output,
                                             uint32_t size);

=============================================================================**/

#include <stddef.h>
#include <math.h>
#include "hvx_internal.h"
#include "qhblas_hvx.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

typedef union
{
    HVX_VectorPair VV;
    struct
    {
        HVX_Vector l;
        HVX_Vector h;
    } V;
} HVX_VP;

int32_t qhblas_hvx_i_vector_norm_ah(
    int16_t *restrict input,
    int64_t *restrict output,
    uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr = (HVX_Vector *) input;
    HVX_Vector sline1p, sline1c, sline1, ssum;
    HVX_Vector zero;
    HVX_VectorPred carry;
    HVX_VP dout, dmpy;
    double out_double;
    double out_double_sqrt;
    int64_t __attribute__((aligned(VLEN))) tmp_buf[16];
    int32_t block, l2fetch_block;
    int32_t leftover = size & 63;
    int32_t vectors_in_rounddown = size / 64;
    int32_t leftover_size = leftover * sizeof(int16_t);

    sline1p = *iptr++;
    zero = Q6_V_vzero();
    dout.VV =  Q6_W_vzero();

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

            dmpy.VV = Q6_Ww_vmpy_VhVh(sline1, sline1);
            ssum = Q6_Vw_vadd_VwVw(dmpy.V.l, dmpy.V.h);

            carry = Q6_Q_xor_QQ(carry, carry);
            dout.V.l = Q6_Vw_vadd_VwVwQ_carry(dout.V.l, ssum, &carry);
            dout.V.h = Q6_Vw_vadd_VwVwQ_carry(dout.V.h, zero, &carry);

            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr, VLEN) && leftover == 0 ? sline1p : *iptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        dmpy.VV = Q6_Ww_vmpy_VhVh(sline1, sline1);
        ssum = Q6_Vw_vadd_VwVw(dmpy.V.l, dmpy.V.h);

        carry = Q6_Q_xor_QQ(carry, carry);
        dout.V.l = Q6_Vw_vadd_VwVwQ_carry(dout.V.l, ssum, &carry);
        dout.V.h = Q6_Vw_vadd_VwVwQ_carry(dout.V.h, zero, &carry);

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

        dmpy.VV = Q6_Ww_vmpy_VhVh(sline1, sline1);
        ssum = Q6_Vw_vadd_VwVw(dmpy.V.l, dmpy.V.h);

        carry = Q6_Q_xor_QQ(carry, carry);
        dout.V.l = Q6_Vw_vadd_VwVwQ_carry(dout.V.l, ssum, &carry);
        dout.V.h = Q6_Vw_vadd_VwVwQ_carry(dout.V.h, zero, &carry);;
    }

    for (int32_t i = 64; i >= 4; i >>= 1)
    {
        carry = Q6_Q_xor_QQ(carry, carry);
        dout.V.l = Q6_Vw_vadd_VwVwQ_carry(dout.V.l,
                                          Q6_V_vlalign_VVR(dout.V.l, zero, i),
                                          &carry);
        dout.V.h = Q6_Vw_vadd_VwVwQ_carry(dout.V.h,
                                          Q6_V_vlalign_VVR(dout.V.h, zero, i),
                                          &carry);
    }

    dout.VV = Q6_W_vshuff_VVR(dout.V.h, dout.V.l, -4);

    *(HVX_Vector *) tmp_buf = dout.V.h;
    out_double = (double)(tmp_buf[15] << 1) / (double)9223372036854775808LLU;
    out_double_sqrt = sqrt(out_double) * (double)9223372036854775808LLU;
    *output = (int64_t)out_double_sqrt;
    return 0;
}
