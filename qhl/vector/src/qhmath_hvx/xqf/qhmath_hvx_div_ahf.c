/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_div_ahf.c

@brief
    Calculate x/y for each element of two input arrays of 16-bit float data,
    using 16-bit arithmetic with HVX instructions.

    Function: den/num (calculate as den * 1/num)

    Function is approximated by invoking qhmath_hvx_inv_vhf() and multiplying 
	the result with the vector corresponding to elements of 2nd i/p array. 
    The result is stored in an output array as a 16-bit half float result.

=============================================================================**/

#if __HVX_ARCH__ >= 79

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include <hexagon_types.h>
#include "qhmath_hvx_vector.h"
#include <stddef.h>

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

int32_t qhmath_hvx_div_ahf(
    __fp16 *restrict input_num,
    __fp16 *restrict input_den,
    __fp16 *restrict output,
    uint32_t size)
{
    if ((input_num == NULL) || (input_den == NULL)
        || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr1 = (HVX_Vector *) input_num;
    HVX_Vector *iptr2 = (HVX_Vector *) input_den;
    HVX_UVector *optr = (HVX_UVector *) output;
    HVX_Vector sline1p, sline1c, sline1, sline2p, sline2c, sline2;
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
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t)input_num);
            sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t)input_den);

            *optr++ = qhmath_hvx_div_vhf(sline1, sline2);
            
			sline1p = sline1c;
            sline2p = sline2c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr1, VLEN) && leftover == 0 ? sline1p : *iptr1++;
        sline2c = is_aligned(iptr2, VLEN) && leftover == 0 ? sline2p : *iptr2++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t)input_num);
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t)input_den);

        *optr++ = qhmath_hvx_div_vhf(sline1, sline2);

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
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t)input_num);
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t)input_den);

        vstu_variable(optr, leftover_size, qhmath_hvx_div_vhf(sline1, sline2));
    }

    return 0;

}	


#endif /* __HVX_ARCH__ >= 79 */
