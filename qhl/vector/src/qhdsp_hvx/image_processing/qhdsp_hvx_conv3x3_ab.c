/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_conv3x3_ab.c

@brief
    Applies a 3x3 kernel to filter an image.
    During the computation, 32bit accumulator is used.

    Function prototype
        int32_t qhdsp_hvx_conv3x3_ab(uint8_t *input, int32_t stride_i,
                                     uint32_t width, uint32_t height,
                                     int8_t *mask, uint32_t shift,
                                     uint8_t *output, int32_t stride_o)

=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"


static void qhdsp_hvx_conv3x3_ab_perrow(
    uint8_t *restrict input,
    int32_t           stride_i,
    uint32_t          width,
    int8_t *restrict  mask,
    uint32_t          shift,
    uint8_t *restrict output,
    int32_t           stride_o)
{
    HEXAGON_Vect32 m2m1m0, m5m4m3, m8m7m6;

    HVX_Vector sline0000, sline0004, sline0128;
    HVX_Vector sline1000, sline1004, sline1128;
    HVX_Vector sline2000, sline2004, sline2128;
    HVX_Vector ssum20, ssum31;
    HVX_Vector sout01, sout01p, sout00;

    HVX_VectorPair dline0000, dline1000, dline2000;
    HVX_VectorPair dsum20, dsum31;

    m2m1m0 = HEXAGON_V32_CREATE_B(0, mask[2], mask[1], mask[0]);
    m5m4m3 = HEXAGON_V32_CREATE_B(0, mask[5], mask[4], mask[3]);
    m8m7m6 = HEXAGON_V32_CREATE_B(0, mask[8], mask[7], mask[6]);

    HVX_Vector *iptr0 = (HVX_Vector *) (input  - 1 * stride_i);
    HVX_Vector *iptr1 = (HVX_Vector *) (input  + 0 * stride_i);
    HVX_Vector *iptr2 = (HVX_Vector *) (input  + 1 * stride_i);
    HVX_Vector *optr0 = (HVX_Vector *) (output + 0 * stride_o);

    sline0000 = *iptr0++;
    sline1000 = *iptr1++;
    sline2000 = *iptr2++;

    sline0128 = Q6_V_vzero();
    sline1128 = Q6_V_vzero();
    sline2128 = Q6_V_vzero();
    sout01p = Q6_V_vzero();

    for (int32_t i = width; i > VLEN; i -= VLEN)
    {
        sline0128 = *iptr0++;
        sline1128 = *iptr1++;
        sline2128 = *iptr2++;

        sline0004 = Q6_V_valign_VVI(sline0128, sline0000, 4);
        sline1004 = Q6_V_valign_VVI(sline1128, sline1000, 4);
        sline2004 = Q6_V_valign_VVI(sline2128, sline2000, 4);

        dline0000 = Q6_W_vcombine_VV(sline0004, sline0000);
        dline1000 = Q6_W_vcombine_VV(sline1004, sline1000);
        dline2000 = Q6_W_vcombine_VV(sline2004, sline2000);

        dsum20 = Q6_Ww_vrmpy_WubRbI(dline0000, m2m1m0, 0);
        dsum31 = Q6_Ww_vrmpy_WubRbI(dline0000, m2m1m0, 1);

        dsum20 = Q6_Ww_vrmpyacc_WwWubRbI(dsum20, dline1000, m5m4m3, 0);
        dsum31 = Q6_Ww_vrmpyacc_WwWubRbI(dsum31, dline1000, m5m4m3, 1);

        dsum20 = Q6_Ww_vrmpyacc_WwWubRbI(dsum20, dline2000, m8m7m6, 0);
        dsum31 = Q6_Ww_vrmpyacc_WwWubRbI(dsum31, dline2000, m8m7m6, 1);

        ssum31 = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum31),
                                      Q6_V_lo_W(dsum31),
                                      shift);
        ssum20 = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum20),
                                      Q6_V_lo_W(dsum20),
                                      shift);
        sout01 = Q6_Vub_vsat_VhVh(ssum31, ssum20);
        sout00 = Q6_V_vlalign_VVI(sout01, sout01p, 1);
        *optr0++ = sout00;

        sline0000 = sline0128;
        sline1000 = sline1128;
        sline2000 = sline2128;

        sout01p = sout01;
    }

    // Unroll once to avoid out-of-boundary load.
    sline0004 = Q6_V_valign_VVI(sline0128, sline0000, 4);
    sline1004 = Q6_V_valign_VVI(sline1128, sline1000, 4);
    sline2004 = Q6_V_valign_VVI(sline2128, sline2000, 4);

    dline0000 = Q6_W_vcombine_VV(sline0004, sline0000);
    dline1000 = Q6_W_vcombine_VV(sline1004, sline1000);
    dline2000 = Q6_W_vcombine_VV(sline2004, sline2000);

    dsum20 = Q6_Ww_vrmpy_WubRbI(dline0000, m2m1m0, 0);
    dsum31 = Q6_Ww_vrmpy_WubRbI(dline0000, m2m1m0, 1);

    dsum20 = Q6_Ww_vrmpyacc_WwWubRbI(dsum20, dline1000, m5m4m3, 0);
    dsum31 = Q6_Ww_vrmpyacc_WwWubRbI(dsum31, dline1000, m5m4m3, 1);

    dsum20 = Q6_Ww_vrmpyacc_WwWubRbI(dsum20, dline2000, m8m7m6, 0);
    dsum31 = Q6_Ww_vrmpyacc_WwWubRbI(dsum31, dline2000, m8m7m6, 1);

    ssum31 = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum31),
                                  Q6_V_lo_W(dsum31),
                                  shift);
    ssum20 = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum20),
                                  Q6_V_lo_W(dsum20),
                                  shift);
    sout01 = Q6_Vub_vsat_VhVh(ssum31, ssum20);
    sout00 = Q6_V_vlalign_VVI(sout01, sout01p, 1);
    *optr0++ = sout00;
}

int32_t qhdsp_hvx_conv3x3_ab(
    uint8_t *restrict input,
    int32_t           stride_i,
    uint32_t          width,
    uint32_t          height,
    int8_t *restrict  mask,
    uint32_t          shift,
    uint8_t *restrict output,
    int32_t           stride_o)
{
    if ((input == NULL) || (mask == NULL) || (output == NULL) || (height < 3)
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

        qhdsp_hvx_conv3x3_ab_perrow(input, stride_i, width, mask,
                                    shift, output, stride_o);

        input += stride_i;
        output += stride_o;
        l2fetch_addr += stride_i;
   }

    return 0;
}
