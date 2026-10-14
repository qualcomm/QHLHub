/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_erode5x5_ab.c

@brief
    Performs 5x5 erosion of an input image.

    Function prototype
        int32_t qhdsp_hvx_erode5x5_ab(uint8_t *input, int32_t stride_i,
                                      uint32_t width, uint32_t height,
                                      uint8_t *output, int32_t stride_o)

=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"


static void qhdsp_hvx_erode5x5_ab_perrow(
    uint8_t *restrict input,
    int32_t           stride_i,
    uint32_t          width,
    uint8_t *restrict output,
    int32_t           stride_o)
{
    HVX_Vector sline0, sline1, sline2, sline3, sline4;
    HVX_Vector svmin0p, svmin0c, svmin0n;
    HVX_Vector svmin0p1, svmin0p2, svmin0n1, svmin0n2, svmin0p12, svmin0n12;
    HVX_Vector sminl12, sminl34, sminl1234, svmin0p12n12;

    HVX_Vector *iptr0 = (HVX_Vector *) (input  - 2 * stride_i);
    HVX_Vector *iptr1 = (HVX_Vector *) (input  - 1 * stride_i);
    HVX_Vector *iptr2 = (HVX_Vector *) (input  + 0 * stride_i);
    HVX_Vector *iptr3 = (HVX_Vector *) (input  + 1 * stride_i);
    HVX_Vector *iptr4 = (HVX_Vector *) (input  + 2 * stride_i);
    HVX_Vector *optr0 = (HVX_Vector *) (output + 0 * stride_o);

    sline0 = *iptr0++;
    sline1 = *iptr1++;
    sline2 = *iptr2++;
    sline3 = *iptr3++;
    sline4 = *iptr4++;

    svmin0p = Q6_V_vzero();
    sminl12 = Q6_Vub_vmin_VubVub(sline1, sline2);
    sminl34 = Q6_Vub_vmin_VubVub(sline3, sline4);
    sminl1234 = Q6_Vub_vmin_VubVub(sminl12, sminl34);
    svmin0c = Q6_Vub_vmin_VubVub(sline0, sminl1234);

    for (int32_t i = width; i > VLEN; i -= VLEN)
    {
        sline0 = *iptr0++;
        sline1 = *iptr1++;
        sline2 = *iptr2++;
        sline3 = *iptr3++;
        sline4 = *iptr4++;

        sminl12 = Q6_Vub_vmin_VubVub(sline1, sline2);
        sminl34 = Q6_Vub_vmin_VubVub(sline3, sline4);
        sminl1234 = Q6_Vub_vmin_VubVub(sminl12, sminl34);
        svmin0n = Q6_Vub_vmin_VubVub(sline0, sminl1234);

        svmin0p1 = Q6_V_vlalign_VVI(svmin0c, svmin0p, 1);
        svmin0p2 = Q6_V_vlalign_VVI(svmin0c, svmin0p, 2);
        svmin0n1 = Q6_V_valign_VVI(svmin0n, svmin0c, 1);
        svmin0n2 = Q6_V_valign_VVI(svmin0n, svmin0c, 2);

        svmin0p12 = Q6_Vub_vmin_VubVub(svmin0p1, svmin0p2);
        svmin0n12 = Q6_Vub_vmin_VubVub(svmin0n1, svmin0n2);
        svmin0p12n12 = Q6_Vub_vmin_VubVub(svmin0p12, svmin0n12);
        *optr0++ = Q6_Vub_vmin_VubVub(svmin0p12n12, svmin0c);

        svmin0p = svmin0c;
        svmin0c = svmin0n;
    }

    // Unroll once to avoid out-of-boundary load.
    sminl12 = Q6_Vub_vmin_VubVub(sline1, sline2);
    sminl34 = Q6_Vub_vmin_VubVub(sline3, sline4);
    sminl1234 = Q6_Vub_vmin_VubVub(sminl12, sminl34);
    svmin0n = Q6_Vub_vmin_VubVub(sline0, sminl1234);

    svmin0p1 = Q6_V_vlalign_VVI(svmin0c, svmin0p, 1);
    svmin0p2 = Q6_V_vlalign_VVI(svmin0c, svmin0p, 2);
    svmin0n1 = Q6_V_valign_VVI(svmin0n, svmin0c, 1);
    svmin0n2 = Q6_V_valign_VVI(svmin0n, svmin0c, 2);

    svmin0p12 = Q6_Vub_vmin_VubVub(svmin0p1, svmin0p2);
    svmin0n12 = Q6_Vub_vmin_VubVub(svmin0n1, svmin0n2);
    svmin0p12n12 = Q6_Vub_vmin_VubVub(svmin0p12, svmin0n12);
    *optr0++ = Q6_Vub_vmin_VubVub(svmin0p12n12, svmin0c);
}

int32_t qhdsp_hvx_erode5x5_ab(
    uint8_t *restrict input,
    int32_t           stride_i,
    uint32_t          width,
    uint32_t          height,
    uint8_t *restrict output,
    int32_t           stride_o)
{
    if ((input == NULL) || (output == NULL) || (height < 5)
        || ((uint32_t) input & (VLEN-1)) || ((uint32_t) output & (VLEN-1))
        || (stride_i & (VLEN-1)) || (width & (VLEN-1)) || (stride_o & (VLEN-1)))
    {
        return -1;
    }

    uint32_t length = height - 4;
    uint8_t *l2fetch_addr = input + 5 * stride_i;

    // Fetch first 5 rows
    l2fetch(input, stride_i, width, 5, 1);

    input += 2 * stride_i;
    output += 2 * stride_o;

    for (uint32_t i = 0; i < length; ++i)
    {
        if (i + 1 < length)
        {
            l2fetch(l2fetch_addr, stride_i, width, 1, 0);
        }

        qhdsp_hvx_erode5x5_ab_perrow(input, stride_i, width, output, stride_o);

        input += stride_i;
        output += stride_o;
        l2fetch_addr += stride_i;
    }

    return 0;
}
