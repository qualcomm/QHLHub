/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_dilate3x3_ab.c

@brief
    Performs 3x3 dilation of an input image.

    Function prototype
        int32_t qhdsp_hvx_dilate3x3_ab(uint8_t *input, int32_t stride_i,
                                       uint32_t width, uint32_t height,
                                       uint8_t *output, int32_t stride_o)

=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"


static void qhdsp_hvx_dilate3x3_ab_perrow(
    uint8_t *restrict input,
    int32_t           stride_i,
    uint32_t          width,
    uint8_t *restrict output,
    int32_t           stride_o)
{
    HVX_Vector sline0, sline1, sline2;
    HVX_Vector svmax0p, svmax0c, svmax0n;
    HVX_Vector svmax0p1, svmax0n1, svmax0p1n1;
    HVX_Vector smaxl12;

    HVX_Vector *iptr0 = (HVX_Vector *) (input  - 1 * stride_i);
    HVX_Vector *iptr1 = (HVX_Vector *) (input  + 0 * stride_i);
    HVX_Vector *iptr2 = (HVX_Vector *) (input  + 1 * stride_i);
    HVX_Vector *optr0 = (HVX_Vector *) (output + 0 * stride_o);

    sline0 = *iptr0++;
    sline1 = *iptr1++;
    sline2 = *iptr2++;

    svmax0p = Q6_V_vzero();
    smaxl12 = Q6_Vub_vmax_VubVub(sline1, sline2);
    svmax0c = Q6_Vub_vmax_VubVub(sline0, smaxl12);

    for (int32_t i = width; i > VLEN; i -= VLEN)
    {
        sline0 = *iptr0++;
        sline1 = *iptr1++;
        sline2 = *iptr2++;

        smaxl12 = Q6_Vub_vmax_VubVub(sline1, sline2);
        svmax0n = Q6_Vub_vmax_VubVub(sline0, smaxl12);

        svmax0p1 = Q6_V_vlalign_VVI(svmax0c, svmax0p, 1);
        svmax0n1 = Q6_V_valign_VVI(svmax0n, svmax0c, 1);

        svmax0p1n1 = Q6_Vub_vmax_VubVub(svmax0n1, svmax0p1);
        *optr0++ = Q6_Vub_vmax_VubVub(svmax0p1n1, svmax0c);

        svmax0p = svmax0c;
        svmax0c = svmax0n;
    }

    // Unroll once to avoid out-of-boundary load.
    smaxl12 = Q6_Vub_vmax_VubVub(sline1, sline2);
    svmax0n = Q6_Vub_vmax_VubVub(sline0, smaxl12);

    svmax0p1 = Q6_V_vlalign_VVI(svmax0c, svmax0p, 1);
    svmax0n1 = Q6_V_valign_VVI(svmax0n, svmax0c, 1);

    svmax0p1n1 = Q6_Vub_vmax_VubVub(svmax0n1, svmax0p1);
    *optr0++ = Q6_Vub_vmax_VubVub(svmax0p1n1, svmax0c);
}

int32_t qhdsp_hvx_dilate3x3_ab(
    uint8_t *restrict input,
    int32_t           stride_i,
    uint32_t          width,
    uint32_t          height,
    uint8_t *restrict output,
    int32_t           stride_o)
{
    if ((input == NULL) || (output == NULL) || (height < 3)
        || ((uint32_t) input & (VLEN-1)) || ((uint32_t) output & (VLEN-1))
        || (stride_i & (VLEN-1)) || (width & (VLEN-1)) || (stride_o & (VLEN-1)))
    {
        return -1;
    }

    uint32_t length = height - 2;
    uint8_t *l2fetch_addr = input + 3 * stride_i;

    // Fetch first 3 rows
    l2fetch(input, stride_i, width, 3, 1);

    input += stride_i;
    output += stride_o;

    for (uint32_t i = 0; i < length; ++i)
    {
        if (i + 1 < length)
        {
            l2fetch(l2fetch_addr, stride_i, width, 1, 0);
        }

        qhdsp_hvx_dilate3x3_ab_perrow(input, stride_i, width, output, stride_o);

        input += stride_i;
        output += stride_o;
        l2fetch_addr += stride_i;
    }

    return 0;
}
