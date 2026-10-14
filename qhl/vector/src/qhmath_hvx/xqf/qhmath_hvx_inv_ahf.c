/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_inv_ahf.c

@brief
    Calculate 1/x for all elements of the input array in 16-bit arithmetic using HVX instructions.

    Function: 1/x

    Function is approximated using 1/x =2^(-log2(x)), where inputs and outputs
	are arrays of 16-bit
	Thus the approximation is performed by invoking log2_vhf() and exp2_vhf() in 
	succession.
    For the case when x=0.0, the output is undefined (NaN).

=============================================================================**/

#if __HVX_ARCH__ >= 79

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include <hexagon_types.h>
#include "qhmath_hvx_vector.h"
#include <stddef.h>

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)


int32_t qhmath_hvx_inv_ahf(__fp16 *restrict input, __fp16 *restrict output, uint32_t size)
{
    /* Check input arguments. Return error status if some argument has invalid value */
    if ((input == 0) || (output == 0) || (size == 0))
    {
        return -1;
    }

    /* Assign address from input and output arrays */
    HVX_Vector *iptr1 = (HVX_Vector *) input;
    HVX_UVector *optr = (HVX_UVector *)output;

    HVX_Vector sline1p, sline1c, sline1;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 63;
    int32_t vectors_in_rounddown = size / 64;
    int32_t leftover_size = leftover * sizeof(__fp16);

    sline1p = *iptr1++;

    for (int32_t i = vectors_in_rounddown - 1; i > 0; i -= BLOCK_SIZE)
    {
        block = Q6_R_min_RR(i, BLOCK_SIZE);
        l2fetch_block = Q6_R_min_RR(i - L2FETCH_AHEAD, BLOCK_SIZE);

        if (l2fetch_block > 0)
        {
            l2fetch(iptr1 + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
        }

        for (int32_t j = 0; j < block; ++j)
        {
            sline1c = *iptr1++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

            *optr++ = qhmath_hvx_inv_vhf(sline1);

            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr1, VLEN) && leftover == 0 ? sline1p : *iptr1++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        *optr++ = qhmath_hvx_inv_vhf(sline1);

        sline1p = sline1c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr1, leftover_size, VLEN)
                   ? sline1p
                   : *iptr1++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        vstu_variable(optr, leftover_size, qhmath_hvx_inv_vhf(sline1));
    }

    return 0;
}


#endif /* __HVX_ARCH__ >= 79 */
