/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_sqrt_aqf32.c

@brief
    HVX function that computes the square root for elements of 32-bit qfloat
    input array and stores the result in the 32-bit qfloat output array.

    Function prototype
        int32_t qhmath_hvx_sqrt_aqf32(qf32_t *input,
                                     qf32_t *output,
                                     uint32_t size);

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include "qhmath_hvx.h"
#include "hvx_internal.h"
#include <hexagon_types.h>
#include "qhmath_hvx_vector.h"


#define BLOCK_SIZE (8 * 1024 / 128) // vector chunks
#define L2FETCH_AHEAD (BLOCK_SIZE)

int32_t qhmath_hvx_sqrt_aqf32(
    qf32_t *restrict input,
    qf32_t *restrict output,
    uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr = (HVX_Vector *)input;
    HVX_UVector *optr = (HVX_UVector *)output;
    HVX_Vector sline1p, sline1c, sline1;

    int32_t block, l2fetch_block;
    int32_t leftover = size & 31;
    int32_t vectors_in_rounddown = size / 32;
    int32_t leftover_size = leftover * sizeof(qf32_t);

    sline1p = *iptr++;

    for (int32_t i = vectors_in_rounddown - 1; i > 0; i -= BLOCK_SIZE)
    {
        block = Q6_R_min_RR(i, BLOCK_SIZE);
        l2fetch_block = Q6_R_min_RR(i - L2FETCH_AHEAD, BLOCK_SIZE);

        if (l2fetch_block > 0)
        {
            l2fetch(iptr + L2FETCH_AHEAD, 128, 128, l2fetch_block, 0);
        }

        for (int32_t j = 0; j < block; ++j)
        {
            sline1c = *iptr++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t)input);

            *optr++ = qhmath_hvx_sqrt_vqf32(sline1);

            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr, 128) && leftover == 0 ? sline1p : *iptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t)input);

        *optr++ = qhmath_hvx_sqrt_vqf32(sline1);

        sline1p = sline1c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr, leftover_size, 128)
                       ? sline1p
                       : *iptr++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t)input);

        vstu_variable(optr, leftover_size, qhmath_hvx_sqrt_vqf32(sline1));
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
