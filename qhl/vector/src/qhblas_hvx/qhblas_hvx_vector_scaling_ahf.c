/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_vector_scaling_ahf.c

@brief
    HVX function that scales 16-bit float input vector with scaling factor
    and stores the result in the 16-bit float output vector.

    Function prototype
        int32_t qhblas_hvx_vector_scaling_ahf(__fp16 *input,
                                              __fp16 *scale_factor,
                                              __fp16 *output,
                                              uint32_t size);

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>
#include "qhblas_hvx.h"
#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

int32_t qhblas_hvx_vector_scaling_ahf(
    __fp16 *restrict input,
    __fp16 *scale_factor,
    __fp16 *restrict output,
    uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr = (HVX_Vector *) input;
    HVX_Vector *optr = (HVX_Vector *) output;
    HVX_Vector sline1p, sline1c, sline1, scale_vec;
    HVX_Vector sout;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 63;
    int32_t vectors_in_rounddown = size / 64;
    int32_t leftover_size = leftover * sizeof(__fp16);

    scale_vec = Q6_Vh_vsplat_R(fp16_to_bits(scale_factor));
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

            sout = Q6_Vqf16_vmpy_VhfVhf(sline1, scale_vec);
            sout = Q6_Vhf_equals_Vqf16(sout);
            vmemu(optr++) = sout;

            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr, VLEN) && leftover == 0 ? sline1p : *iptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        sout = Q6_Vqf16_vmpy_VhfVhf(sline1, scale_vec);
        sout = Q6_Vhf_equals_Vqf16(sout);
        vmemu(optr++) = sout;

        sline1p = sline1c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr, leftover_size, VLEN)
                   ? sline1p
                   : *iptr++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        sout = Q6_Vqf16_vmpy_VhfVhf(sline1, scale_vec);
        sout = Q6_Vhf_equals_Vqf16(sout);
        vstu_variable(optr, leftover_size, sout);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
