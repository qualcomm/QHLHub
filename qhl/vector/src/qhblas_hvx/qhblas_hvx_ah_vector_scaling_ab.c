/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_ah_vector_scaling_ab.c

@brief
    HVX function that scales 8-bit input vector with scaling factor
    and stores the result in the 16-bit output vector.

    Function prototype
        int32_t qhblas_hvx_ah_vector_scaling_ab(int8_t *input,
                                                int8_t scale_factor,
                                                int16_t *output,
                                                uint32_t size);

=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

int32_t qhblas_hvx_ah_vector_scaling_ab(
    int8_t *restrict input,
    int8_t scale_factor,
    int16_t *restrict output,
    uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr = (HVX_Vector *) input;
    HVX_Vector *optr = (HVX_Vector *) output;
    HVX_Vector sline1p, sline1c, sline1, scale_vec;
    HVX_VectorPair dout;
    int32_t block, l2fetch_block;
    int32_t leftover = size & (VLEN-1);
    int32_t vectors_in_rounddown = size / VLEN;
    int32_t leftover_size = leftover * sizeof(int8_t);
    int32_t leftover_out_size = leftover * sizeof(int16_t);

    scale_vec = Q6_Vb_vsplat_R(scale_factor);
    sline1p = *iptr++;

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

            dout = Q6_Wh_vmpy_VbVb(sline1, scale_vec);
            dout = Q6_W_vshuff_VVR(Q6_Vh_vasl_VhR(Q6_V_hi_W(dout), 1),
                                   Q6_Vh_vasl_VhR(Q6_V_lo_W(dout), 1),
                                   -2);

            vmemu(optr++) = Q6_V_lo_W(dout);
            vmemu(optr++) = Q6_V_hi_W(dout);

            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr, VLEN) && leftover == 0 ? sline1p : *iptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        dout = Q6_Wh_vmpy_VbVb(sline1, scale_vec);
        dout = Q6_W_vshuff_VVR(Q6_Vh_vasl_VhR(Q6_V_hi_W(dout), 1),
                               Q6_Vh_vasl_VhR(Q6_V_lo_W(dout), 1),
                               -2);

        vmemu(optr++) = Q6_V_lo_W(dout);
        vmemu(optr++) = Q6_V_hi_W(dout);

        sline1p = sline1c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr, leftover_size, VLEN)
                   ? sline1p
                   : *iptr++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        dout = Q6_Wh_vmpy_VbVb(sline1, scale_vec);
        dout = Q6_W_vshuff_VVR(Q6_Vh_vasl_VhR(Q6_V_hi_W(dout), 1),
                               Q6_Vh_vasl_VhR(Q6_V_lo_W(dout), 1),
                               -2);
        vstdu_variable(optr, leftover_out_size, dout);
    }

    return 0;
}
