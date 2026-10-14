/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_clipping_af.c

@brief
    HVX function that clips 32-bit float values from input array and store
    results to the same-size output array. If particular member is greather
    than high_level parameter, its value is set to the high_level. If member's
    value is lower than low_level parameter, value of that member is set
    to the low_value.

    Function prototype
        int32_t qhmath_hvx_clipping_af(float *input, float *output,  float *output, uint32_t size, float low_level,
                                    float high_level);

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>
#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

static HVX_INLINE_ALWAYS uint32_t float_to_bits(float x)
{
    union { float f; uint32_t i; } fp32 = { .f = x };
    return fp32.i;
}

int32_t qhmath_hvx_clipping_af(
    float *restrict input,
    float *restrict output,
    uint32_t size,
    float low_level,
    float high_level)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr = (HVX_Vector *) input;
    HVX_UVector *optr = (HVX_UVector *) output;
    HVX_Vector sline1p, sline1c, sline1;
    HVX_Vector sout, low_level_vec, high_level_vec;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 31;
    int32_t vectors_in_rounddown = size / 32;
    int32_t leftover_size = leftover * sizeof(float);

    sline1p = *iptr++;
    low_level_vec = Q6_V_vsplat_R(float_to_bits(low_level));
    high_level_vec = Q6_V_vsplat_R(float_to_bits(high_level));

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

            sout = Q6_Vsf_vmin_VsfVsf(sline1, high_level_vec);
            sout = Q6_Vsf_vmax_VsfVsf(sout, low_level_vec);
            *optr++ = sout;

            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr, VLEN) && leftover == 0 ? sline1p : *iptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        sout = Q6_Vsf_vmin_VsfVsf(sline1, high_level_vec);
        sout = Q6_Vsf_vmax_VsfVsf(sout, low_level_vec);
        *optr++ = sout;

        sline1p = sline1c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr, leftover_size, VLEN)
                   ? sline1p
                   : *iptr++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        sout = Q6_Vsf_vmin_VsfVsf(sline1, high_level_vec);
        sout = Q6_Vsf_vmax_VsfVsf(sout, low_level_vec);
        vstu_variable(optr, leftover_size, sout);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
