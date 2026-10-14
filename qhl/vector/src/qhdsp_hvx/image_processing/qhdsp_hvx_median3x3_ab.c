/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_median3x3_ab.c

@brief
    Performs 3x3 median filter operation on an input image.

    Function prototype
        int32_t qhdsp_hvx_median3x3_ab(uint8_t *input, int32_t stride_i,
                                       uint32_t width, uint32_t height,
                                       uint8_t *output, int32_t stride_o)

=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"


static void qhdsp_hvx_median3x3_ab_perrow(
    uint8_t *restrict input,
    int32_t           stride_i,
    uint32_t          width,
    uint8_t *restrict output,
    int32_t           stride_o)
{
    HVX_Vector sline0, sline1, sline2, smaxr01, sminr01;
    HVX_Vector srmaxv0, srmaxv1, srminv0, srminv1, srmidv0, srmidv1;
    HVX_Vector srmax0, srmax1, srmax2, srmin0, srmin1, srmin2;
    HVX_Vector srmid0, srmid1, srmid2;
    HVX_Vector sminrmax01, smaxrmin01, smaxrmid01, sminrmid01;
    HVX_Vector sminmax, smaxmin, smidmid, smaxt, smint, smedian;

    HVX_Vector *iptr0 = (HVX_Vector *) (input  - 1 * stride_i);
    HVX_Vector *iptr1 = (HVX_Vector *) (input  + 0 * stride_i);
    HVX_Vector *iptr2 = (HVX_Vector *) (input  + 1 * stride_i);
    HVX_Vector *optr  = (HVX_Vector *) (output + 0 * stride_o);

    srmaxv0 = Q6_V_vzero();
    srminv0 = Q6_V_vzero();
    srmidv0 = Q6_V_vzero();

    sline0 = *iptr0++;
    sline1 = *iptr1++;
    sline2 = *iptr2++;

    smaxr01 = Q6_Vub_vmax_VubVub(sline0, sline1);
    sminr01 = Q6_Vub_vmin_VubVub(sline0, sline1);
    srmaxv1 = Q6_Vub_vmax_VubVub(smaxr01, sline2);
    srminv1 = Q6_Vub_vmin_VubVub(sminr01, sline2);
    srmidv1 = Q6_Vub_vmin_VubVub(smaxr01, sline2);
    srmidv1 = Q6_Vub_vmax_VubVub(sminr01, srmidv1);

    for (int32_t i = width; i > VLEN; i -= VLEN)
    {
        srmax0 = Q6_V_vlalign_VVI(srmaxv1, srmaxv0, 1);
        srmin0 = Q6_V_vlalign_VVI(srminv1, srminv0, 1);
        srmid0 = Q6_V_vlalign_VVI(srmidv1, srmidv0, 1);

        srmaxv0 = srmaxv1;
        srminv0 = srminv1;
        srmidv0 = srmidv1;

        sline0 = *iptr0++;
        sline1 = *iptr1++;
        sline2 = *iptr2++;

        // Step 1. sort 3 columns
        smaxr01 = Q6_Vub_vmax_VubVub(sline0, sline1);
        sminr01 = Q6_Vub_vmin_VubVub(sline0, sline1);
        srmaxv1 = Q6_Vub_vmax_VubVub(smaxr01, sline2);
        srminv1 = Q6_Vub_vmin_VubVub(sminr01, sline2);
        srmidv1 = Q6_Vub_vmin_VubVub(smaxr01, sline2);
        srmidv1 = Q6_Vub_vmax_VubVub(sminr01, srmidv1);

        // Step 2.
        srmax1 = srmaxv0;
        srmin1 = srminv0;
        srmid1 = srmidv0;

        srmax2 = Q6_V_valign_VVI(srmaxv1, srmaxv0, 1);
        srmin2 = Q6_V_valign_VVI(srminv1, srminv0, 1);
        srmid2 = Q6_V_valign_VVI(srmidv1, srmidv0, 1);

        // Find minimum value of maximums
        sminrmax01 = Q6_Vub_vmin_VubVub(srmax0, srmax1);
        sminmax    = Q6_Vub_vmin_VubVub(sminrmax01, srmax2);
        // Find maximum value of minimums
        smaxrmin01 = Q6_Vub_vmax_VubVub(srmin0, srmin1);
        smaxmin    = Q6_Vub_vmax_VubVub(smaxrmin01, srmin2);
        // Find middle value of medians
        smaxrmid01 = Q6_Vub_vmax_VubVub(srmid0, srmid1);
        sminrmid01 = Q6_Vub_vmin_VubVub(srmid0, srmid1);
        smidmid    = Q6_Vub_vmin_VubVub(smaxrmid01, srmid2);
        smidmid    = Q6_Vub_vmax_VubVub(sminrmid01, smidmid);

        // Step 3. Find middle of minmax, maxmin, midmid
        smaxt   = Q6_Vub_vmax_VubVub(sminmax, smaxmin);
        smint   = Q6_Vub_vmin_VubVub(sminmax, smaxmin);
        smedian = Q6_Vub_vmin_VubVub(smaxt, smidmid);
        smedian = Q6_Vub_vmax_VubVub(smint, smedian);

        *optr++ = smedian;
    }

    // Unroll once to avoid out-of-boundary load
    srmax0 = Q6_V_vlalign_VVI(srmaxv1, srmaxv0, 1);
    srmin0 = Q6_V_vlalign_VVI(srminv1, srminv0, 1);
    srmid0 = Q6_V_vlalign_VVI(srmidv1, srmidv0, 1);

    srmaxv0 = srmaxv1;
    srminv0 = srminv1;
    srmidv0 = srmidv1;

    // Step 1. sort 3 columns
    smaxr01 = Q6_Vub_vmax_VubVub(sline0, sline1);
    sminr01 = Q6_Vub_vmin_VubVub(sline0, sline1);
    srmaxv1 = Q6_Vub_vmax_VubVub(smaxr01, sline2);
    srminv1 = Q6_Vub_vmin_VubVub(sminr01, sline2);
    srmidv1 = Q6_Vub_vmin_VubVub(smaxr01, sline2);
    srmidv1 = Q6_Vub_vmax_VubVub(sminr01, srmidv1);

    // Step 2.
    srmax1 = srmaxv0;
    srmin1 = srminv0;
    srmid1 = srmidv0;

    srmax2 = Q6_V_valign_VVI(srmaxv1, srmaxv0, 1);
    srmin2 = Q6_V_valign_VVI(srminv1, srminv0, 1);
    srmid2 = Q6_V_valign_VVI(srmidv1, srmidv0, 1);

    // Find minimum value of maximums
    sminrmax01 = Q6_Vub_vmin_VubVub(srmax0, srmax1);
    sminmax    = Q6_Vub_vmin_VubVub(sminrmax01, srmax2);
    // Find maximum value of minimums
    smaxrmin01 = Q6_Vub_vmax_VubVub(srmin0, srmin1);
    smaxmin    = Q6_Vub_vmax_VubVub(smaxrmin01, srmin2);
    // Find middle value of medians
    smaxrmid01 = Q6_Vub_vmax_VubVub(srmid0, srmid1);
    sminrmid01 = Q6_Vub_vmin_VubVub(srmid0, srmid1);
    smidmid    = Q6_Vub_vmin_VubVub(smaxrmid01, srmid2);
    smidmid    = Q6_Vub_vmax_VubVub(sminrmid01, smidmid);

    // Step 3. Find middle of minmax, maxmin, midmid
    smaxt   = Q6_Vub_vmax_VubVub(sminmax, smaxmin);
    smint   = Q6_Vub_vmin_VubVub(sminmax, smaxmin);
    smedian = Q6_Vub_vmin_VubVub(smaxt, smidmid);
    smedian = Q6_Vub_vmax_VubVub(smint, smedian);

    *optr++ = smedian;
}

int32_t qhdsp_hvx_median3x3_ab(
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

        qhdsp_hvx_median3x3_ab_perrow(input, stride_i, width, output, stride_o);

        input += stride_i;
        output += stride_o;
        l2fetch_addr += stride_i;
    }

    return 0;
}
