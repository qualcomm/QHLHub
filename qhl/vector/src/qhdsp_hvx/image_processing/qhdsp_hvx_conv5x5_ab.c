/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_conv5x5_ab.c

@brief
    Applies a 5x5 kernel to filter an image.
    During the computation, 32bit accumulator is used.

    Function prototype
        int32_t qhdsp_hvx_conv5x5_ab(uint8_t *input, int32_t stride_i,
                                     uint32_t width, uint32_t height,
                                     int8_t *mask, uint32_t shift,
                                     uint8_t *output, int32_t stride_o)

=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"


static void qhdsp_hvx_conv5x5_ab_perrow(
    uint8_t *restrict input,
    int32_t           stride_i,
    uint32_t          width,
    int8_t *restrict  mask,
    uint32_t          shift,
    uint8_t *restrict output,
    int32_t           stride_o)
{
    HEXAGON_Vect32 m4, m3m2m1m0;
    HEXAGON_Vect32 m9, m8m7m6m5;
    HEXAGON_Vect32 m14, m13m12m11m10;
    HEXAGON_Vect32 m19, m18m17m16m15;
    HEXAGON_Vect32 m24, m23m22m21m20;

    HVX_Vector sline0000, sline0004, sline0128;
    HVX_Vector sline1000, sline1004, sline1128;
    HVX_Vector sline2000, sline2004, sline2128;
    HVX_Vector sline3000, sline3004, sline3128;
    HVX_Vector sline4000, sline4004, sline4128;

    HVX_Vector ssum20, ssum31;
    HVX_Vector sout01, sout01p, sout00;

    HVX_VectorPair dline0000, dline0004, dline1000, dline1004;
    HVX_VectorPair dline2000, dline2004, dline3000, dline3004;
    HVX_VectorPair dline4000, dline4004;
    HVX_VectorPair dsum020, dsum031;

    m3m2m1m0 = HEXAGON_V32_CREATE_B(mask[3], mask[2], mask[1], mask[0]);
    m4 = HEXAGON_V32_CREATE_B(0, 0, 0, mask[4]);
    m8m7m6m5 = HEXAGON_V32_CREATE_B(mask[8], mask[7], mask[6], mask[5]);
    m9 = HEXAGON_V32_CREATE_B(0, 0, 0, mask[9]);
    m13m12m11m10 = HEXAGON_V32_CREATE_B(mask[13], mask[12], mask[11], mask[10]);
    m14 = HEXAGON_V32_CREATE_B(0, 0, 0, mask[14]);
    m18m17m16m15 = HEXAGON_V32_CREATE_B(mask[18], mask[17], mask[16], mask[15]);
    m19 = HEXAGON_V32_CREATE_B(0, 0, 0, mask[19]);
    m23m22m21m20 = HEXAGON_V32_CREATE_B(mask[23], mask[22], mask[21], mask[20]);
    m24 = HEXAGON_V32_CREATE_B(0, 0, 0, mask[24]);

    HVX_Vector *iptr0 = (HVX_Vector *) (input  - 2 * stride_i);
    HVX_Vector *iptr1 = (HVX_Vector *) (input  - 1 * stride_i);
    HVX_Vector *iptr2 = (HVX_Vector *) (input  + 0 * stride_i);
    HVX_Vector *iptr3 = (HVX_Vector *) (input  + 1 * stride_i);
    HVX_Vector *iptr4 = (HVX_Vector *) (input  + 2 * stride_i);
    HVX_Vector *optr0 = (HVX_Vector *) (output + 0 * stride_o);

    sline0000 = *iptr0++;
    sline1000 = *iptr1++;
    sline2000 = *iptr2++;
    sline3000 = *iptr3++;
    sline4000 = *iptr4++;

    sline0128 = Q6_V_vzero();
    sline1128 = Q6_V_vzero();
    sline2128 = Q6_V_vzero();
    sline3128 = Q6_V_vzero();
    sline4128 = Q6_V_vzero();
    sout01p = Q6_V_vzero();

    for (int32_t i = width; i > VLEN; i -= VLEN)
    {
        sline0128 = *iptr0++;
        sline1128 = *iptr1++;
        sline2128 = *iptr2++;
        sline3128 = *iptr3++;
        sline4128 = *iptr4++;

        sline0004 = Q6_V_valign_VVI(sline0128, sline0000, 4);
        sline1004 = Q6_V_valign_VVI(sline1128, sline1000, 4);
        sline2004 = Q6_V_valign_VVI(sline2128, sline2000, 4);
        sline3004 = Q6_V_valign_VVI(sline3128, sline3000, 4);
        sline4004 = Q6_V_valign_VVI(sline4128, sline4000, 4);

        dline0000 = Q6_W_vcombine_VV(sline0004, sline0000);
        dline0004 = Q6_W_vcombine_VV(sline0004, sline0004);
        dline1000 = Q6_W_vcombine_VV(sline1004, sline1000);
        dline1004 = Q6_W_vcombine_VV(sline1004, sline1004);
        dline2000 = Q6_W_vcombine_VV(sline2004, sline2000);
        dline2004 = Q6_W_vcombine_VV(sline2004, sline2004);
        dline3000 = Q6_W_vcombine_VV(sline3004, sline3000);
        dline3004 = Q6_W_vcombine_VV(sline3004, sline3004);
        dline4000 = Q6_W_vcombine_VV(sline4004, sline4000);
        dline4004 = Q6_W_vcombine_VV(sline4004, sline4004);

        dsum020 = Q6_Ww_vrmpy_WubRbI(dline0000, m3m2m1m0, 0);
        dsum031 = Q6_Ww_vrmpy_WubRbI(dline0000, m3m2m1m0, 1);
        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline0004, m4, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline0004, m4, 1);

        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline1000, m8m7m6m5, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline1000, m8m7m6m5, 1);
        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline1004, m9, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline1004, m9, 1);

        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline2000, m13m12m11m10, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline2000, m13m12m11m10, 1);
        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline2004, m14, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline2004, m14, 1);

        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline3000, m18m17m16m15, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline3000, m18m17m16m15, 1);
        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline3004, m19, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline3004, m19, 1);

        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline4000, m23m22m21m20, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline4000, m23m22m21m20, 1);
        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline4004, m24, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline4004, m24, 1);

        ssum31 = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum031),
                                      Q6_V_lo_W(dsum031),
                                      shift);
        ssum20 = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum020),
                                      Q6_V_lo_W(dsum020),
                                      shift);
        sout01 = Q6_Vub_vsat_VhVh(ssum31, ssum20);
        sout00 = Q6_V_vlalign_VVI(sout01, sout01p, 2);
        *optr0++ = sout00;

        sline0000 = sline0128;
        sline1000 = sline1128;
        sline2000 = sline2128;
        sline3000 = sline3128;
        sline4000 = sline4128;

        sout01p = sout01;
    }

    // Unroll once to avoid out-of-boundary load.
    sline0004 = Q6_V_valign_VVI(sline0128, sline0000, 4);
    sline1004 = Q6_V_valign_VVI(sline1128, sline1000, 4);
    sline2004 = Q6_V_valign_VVI(sline2128, sline2000, 4);
    sline3004 = Q6_V_valign_VVI(sline3128, sline3000, 4);
    sline4004 = Q6_V_valign_VVI(sline4128, sline4000, 4);

    dline0000 = Q6_W_vcombine_VV(sline0004, sline0000);
    dline0004 = Q6_W_vcombine_VV(sline0004, sline0004);
    dline1000 = Q6_W_vcombine_VV(sline1004, sline1000);
    dline1004 = Q6_W_vcombine_VV(sline1004, sline1004);
    dline2000 = Q6_W_vcombine_VV(sline2004, sline2000);
    dline2004 = Q6_W_vcombine_VV(sline2004, sline2004);
    dline3000 = Q6_W_vcombine_VV(sline3004, sline3000);
    dline3004 = Q6_W_vcombine_VV(sline3004, sline3004);
    dline4000 = Q6_W_vcombine_VV(sline4004, sline4000);
    dline4004 = Q6_W_vcombine_VV(sline4004, sline4004);

    dsum020 = Q6_Ww_vrmpy_WubRbI(dline0000, m3m2m1m0, 0);
    dsum031 = Q6_Ww_vrmpy_WubRbI(dline0000, m3m2m1m0, 1);
    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline0004, m4, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline0004, m4, 1);

    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline1000, m8m7m6m5, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline1000, m8m7m6m5, 1);
    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline1004, m9, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline1004, m9, 1);

    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline2000, m13m12m11m10, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline2000, m13m12m11m10, 1);
    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline2004, m14, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline2004, m14, 1);

    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline3000, m18m17m16m15, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline3000, m18m17m16m15, 1);
    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline3004, m19, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline3004, m19, 1);

    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline4000, m23m22m21m20, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline4000, m23m22m21m20, 1);
    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline4004, m24, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline4004, m24, 1);

    ssum31 = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum031),
                                  Q6_V_lo_W(dsum031),
                                  shift);
    ssum20 = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum020),
                                  Q6_V_lo_W(dsum020),
                                  shift);
    sout01 = Q6_Vub_vsat_VhVh(ssum31, ssum20);
    sout00 = Q6_V_vlalign_VVI(sout01, sout01p, 2);
    *optr0++ = sout00;
}

int32_t qhdsp_hvx_conv5x5_ab(
    uint8_t *restrict input,
    int32_t           stride_i,
    uint32_t          width,
    uint32_t          height,
    int8_t *restrict  mask,
    uint32_t          shift,
    uint8_t *restrict output,
    int32_t           stride_o)
{
    if ((input == NULL) || (mask == NULL) || (output == NULL) || (height < 5)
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

        qhdsp_hvx_conv5x5_ab_perrow(input, stride_i, width, mask,
                                    shift, output, stride_o);

        input += stride_i;
        output += stride_o;
        l2fetch_addr += stride_i;
    }

    return 0;
}
