/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_f_vector_self_max_af.c

@brief
    HVX function that calculates maximum element of 32-bit float input vector.

    Function prototype
        int32_t qhblas_hvx_f_vector_self_max_af(float *input, float *maximum,
                                               uint32_t size);

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>
#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

// Use volatile to prevent compiler from generating vextract.

static inline int32_t float_to_int(volatile float *input)
{
    union { float f; int32_t i; } fp32 = { .f = *input };
    return fp32.i;
}

int32_t qhblas_hvx_f_vector_self_max_af(
    float *restrict input,
    float *restrict maximum,
    uint32_t size)
{
    if ((input == NULL) || (maximum == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr = (HVX_Vector *) input;
    HVX_Vector sline1p, sline1c, sline1;
    HVX_Vector sout, first;
    float __attribute__((aligned(VLEN))) tmp_buf[32];
    int32_t block, l2fetch_block;
    int32_t leftover = size & 31;
    int32_t vectors_in_rounddown = size / 32;
    int32_t leftover_size = leftover * sizeof(float);

    sline1p = *iptr++;
    sout = Q6_V_vsplat_R(float_to_int(input));
    first = Q6_V_vsplat_R(float_to_int(input));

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

            sout = Q6_Vsf_vmax_VsfVsf(sout, sline1);

            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr, VLEN) && leftover == 0 ? sline1p : *iptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        sout = Q6_Vsf_vmax_VsfVsf(sout, sline1);

        sline1p = sline1c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr, leftover_size, VLEN)
                   ? sline1p
                   : *iptr++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        // Fill unused data with first element.
        sline1 = Q6_V_valign_VVR(sline1, first, leftover_size);

        sout = Q6_Vsf_vmax_VsfVsf(sout, sline1);
    }

    for (int32_t i = 64; i >= 4; i >>= 1)
    {
        sout = Q6_Vsf_vmax_VsfVsf(sout, Q6_V_vlalign_VVR(sout, first, i));
    }

    *(HVX_Vector *) tmp_buf = sout;
    *maximum = tmp_buf[31];
    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
