/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_w_vector_norm_ab.c

@brief
    HVX function that calculates norm of two input 8-bit vectors.

    Function prototype
        int32_t qhblas_hvx_w_vector_norm_ab(int8_t *input int32_t *output,
                                             uint32_t size);

=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"

#include "qhblas_hvx.h"
#include "qhmath.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

int32_t qhblas_hvx_w_vector_norm_ab(
    int8_t *restrict input,
    int32_t *restrict output,
    uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr = (HVX_Vector *) input;
    HVX_Vector sline1p, sline1c, sline1;
    HVX_Vector sout, zero;
    HVX_VectorPair dmpy, dout;
    float out_float, out_float_sqrtf;
    int32_t __attribute__((aligned(VLEN))) tmp_buf[32];
    int32_t block, l2fetch_block;
    int32_t leftover = size & (VLEN-1);
    int32_t vectors_in_rounddown = size / VLEN;
    int32_t leftover_size = leftover * sizeof(int8_t);

    sline1p = *iptr++;
    zero = Q6_V_vzero();
    dout =  Q6_W_vzero();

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

            dmpy = Q6_Wh_vmpy_VbVb(sline1, sline1);
            dout = Q6_Ww_vaddacc_WwVhVh(dout, Q6_V_hi_W(dmpy), Q6_V_lo_W(dmpy));

            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr, VLEN) && leftover == 0 ? sline1p : *iptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        dmpy = Q6_Wh_vmpy_VbVb(sline1, sline1);
        dout = Q6_Ww_vaddacc_WwVhVh(dout, Q6_V_hi_W(dmpy), Q6_V_lo_W(dmpy));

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

        dmpy = Q6_Wh_vmpy_VbVb(sline1, sline1);
        dout = Q6_Ww_vaddacc_WwVhVh(dout, Q6_V_hi_W(dmpy), Q6_V_lo_W(dmpy));
    }

    sout = Q6_Vw_vadd_VwVw(Q6_V_hi_W(dout), Q6_V_lo_W(dout));

    for (int32_t i = 64; i >= 4; i >>= 1)
    {
        sout = Q6_Vw_vadd_VwVw(sout, Q6_V_vlalign_VVR(sout, zero, i));
    }

    *(HVX_Vector *) tmp_buf = sout;
    out_float = (float)(tmp_buf[31] << 1) / (float)2147483648;
    out_float_sqrtf = qhmath_sqrt_f(out_float) * (float)2147483648;
    *output = (int32_t)out_float_sqrtf;
    return 0;
}
