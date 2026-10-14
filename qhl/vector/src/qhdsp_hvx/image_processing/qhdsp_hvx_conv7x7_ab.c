/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_conv7x7_ab.c

@brief
    Applies a 7x7 kernel to filter an image.
    During the computation, 32bit accumulator is used.

    Function prototype
        int32_t qhdsp_hvx_conv7x7_ab(uint8_t *input, int32_t stride_i,
                                     uint32_t width, uint32_t height,
                                     int8_t *mask, uint32_t shift,
                                     uint8_t *output, int32_t stride_o)

=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"


static void qhdsp_hvx_conv7x7_ab_perrow(
    uint8_t *restrict input,
    int32_t           stride_i,
    uint32_t          width,
    int8_t *restrict  mask,
    uint32_t          shift,
    uint8_t *restrict output,
    int32_t           stride_o)
{
    HEXAGON_Vect32 m6m5m4, m3m2m1m0;
    HEXAGON_Vect32 m13m12m11, m10m9m8m7;
    HEXAGON_Vect32 m20m19m18, m17m16m15m14;
    HEXAGON_Vect32 m27m26m25, m24m23m22m21;
    HEXAGON_Vect32 m34m33m32, m31m30m29m28;
    HEXAGON_Vect32 m41m40m39, m38m37m36m35;
    HEXAGON_Vect32 m48m47m46, m45m44m43m42;

    HVX_Vector sline0000, sline0004, sline0008, sline0128;
    HVX_Vector sline1000, sline1004, sline1008, sline1128;
    HVX_Vector sline2000, sline2004, sline2008, sline2128;
    HVX_Vector sline3000, sline3004, sline3008, sline3128;
    HVX_Vector sline4000, sline4004, sline4008, sline4128;
    HVX_Vector sline5000, sline5004, sline5008, sline5128;
    HVX_Vector sline6000, sline6004, sline6008, sline6128;

    HVX_Vector ssum20, ssum31;
    HVX_Vector sout01, sout01p, sout00;

    HVX_VectorPair dline0000, dline0004, dline1000, dline1004;
    HVX_VectorPair dline2000, dline2004, dline3000, dline3004;
    HVX_VectorPair dline4000, dline4004, dline5000, dline5004;
    HVX_VectorPair dline6000, dline6004;
    HVX_VectorPair dsum020, dsum031;

    m3m2m1m0 = HEXAGON_V32_CREATE_B(mask[3], mask[2], mask[1], mask[0]);
    m6m5m4 = HEXAGON_V32_CREATE_B(0, mask[6], mask[5], mask[4]);
    m10m9m8m7 = HEXAGON_V32_CREATE_B(mask[10], mask[9], mask[8], mask[7]);
    m13m12m11 = HEXAGON_V32_CREATE_B(0, mask[13], mask[12], mask[11]);
    m17m16m15m14 = HEXAGON_V32_CREATE_B(mask[17], mask[16], mask[15], mask[14]);
    m20m19m18 = HEXAGON_V32_CREATE_B(0, mask[20], mask[19], mask[18]);
    m24m23m22m21 = HEXAGON_V32_CREATE_B(mask[24], mask[23], mask[22], mask[21]);
    m27m26m25 = HEXAGON_V32_CREATE_B(0, mask[27], mask[26], mask[25]);
    m31m30m29m28 = HEXAGON_V32_CREATE_B(mask[31], mask[30], mask[29], mask[28]);
    m34m33m32 = HEXAGON_V32_CREATE_B(0, mask[34], mask[33], mask[32]);
    m38m37m36m35 = HEXAGON_V32_CREATE_B(mask[38], mask[37], mask[36], mask[35]);
    m41m40m39 = HEXAGON_V32_CREATE_B(0, mask[41], mask[40], mask[39]);
    m45m44m43m42 = HEXAGON_V32_CREATE_B(mask[45], mask[44], mask[43], mask[42]);
    m48m47m46 = HEXAGON_V32_CREATE_B(0, mask[48], mask[47], mask[46]);

    HVX_Vector *iptr0 = (HVX_Vector *) (input  - 3 * stride_i);
    HVX_Vector *iptr1 = (HVX_Vector *) (input  - 2 * stride_i);
    HVX_Vector *iptr2 = (HVX_Vector *) (input  - 1 * stride_i);
    HVX_Vector *iptr3 = (HVX_Vector *) (input  + 0 * stride_i);
    HVX_Vector *iptr4 = (HVX_Vector *) (input  + 1 * stride_i);
    HVX_Vector *iptr5 = (HVX_Vector *) (input  + 2 * stride_i);
    HVX_Vector *iptr6 = (HVX_Vector *) (input  + 3 * stride_i);
    HVX_Vector *optr0 = (HVX_Vector *) (output + 0 * stride_o);

    sline0000 = *iptr0++;
    sline1000 = *iptr1++;
    sline2000 = *iptr2++;
    sline3000 = *iptr3++;
    sline4000 = *iptr4++;
    sline5000 = *iptr5++;
    sline6000 = *iptr6++;

    sline0128 = Q6_V_vzero();
    sline1128 = Q6_V_vzero();
    sline2128 = Q6_V_vzero();
    sline3128 = Q6_V_vzero();
    sline4128 = Q6_V_vzero();
    sline5128 = Q6_V_vzero();
    sline6128 = Q6_V_vzero();
    sout01p = Q6_V_vzero();

    for (int32_t i = width; i > VLEN; i -= VLEN)
    {
        sline0128 = *iptr0++;
        sline1128 = *iptr1++;
        sline2128 = *iptr2++;
        sline3128 = *iptr3++;
        sline4128 = *iptr4++;
        sline5128 = *iptr5++;
        sline6128 = *iptr6++;

        sline0004 = Q6_V_valign_VVI(sline0128, sline0000, 4);
        sline0008 = Q6_V_valign_VVR(sline0128, sline0000, 8);
        sline1004 = Q6_V_valign_VVI(sline1128, sline1000, 4);
        sline1008 = Q6_V_valign_VVR(sline1128, sline1000, 8);
        sline2004 = Q6_V_valign_VVI(sline2128, sline2000, 4);
        sline2008 = Q6_V_valign_VVR(sline2128, sline2000, 8);
        sline3004 = Q6_V_valign_VVI(sline3128, sline3000, 4);
        sline3008 = Q6_V_valign_VVR(sline3128, sline3000, 8);
        sline4004 = Q6_V_valign_VVI(sline4128, sline4000, 4);
        sline4008 = Q6_V_valign_VVR(sline4128, sline4000, 8);
        sline5004 = Q6_V_valign_VVI(sline5128, sline5000, 4);
        sline5008 = Q6_V_valign_VVR(sline5128, sline5000, 8);
        sline6004 = Q6_V_valign_VVI(sline6128, sline6000, 4);
        sline6008 = Q6_V_valign_VVR(sline6128, sline6000, 8);

        dline0000 = Q6_W_vcombine_VV(sline0004, sline0000);
        dline0004 = Q6_W_vcombine_VV(sline0008, sline0004);
        dline1000 = Q6_W_vcombine_VV(sline1004, sline1000);
        dline1004 = Q6_W_vcombine_VV(sline1008, sline1004);
        dline2000 = Q6_W_vcombine_VV(sline2004, sline2000);
        dline2004 = Q6_W_vcombine_VV(sline2008, sline2004);
        dline3000 = Q6_W_vcombine_VV(sline3004, sline3000);
        dline3004 = Q6_W_vcombine_VV(sline3008, sline3004);
        dline4000 = Q6_W_vcombine_VV(sline4004, sline4000);
        dline4004 = Q6_W_vcombine_VV(sline4008, sline4004);
        dline5000 = Q6_W_vcombine_VV(sline5004, sline5000);
        dline5004 = Q6_W_vcombine_VV(sline5008, sline5004);
        dline6000 = Q6_W_vcombine_VV(sline6004, sline6000);
        dline6004 = Q6_W_vcombine_VV(sline6008, sline6004);

        dsum020 = Q6_Ww_vrmpy_WubRbI(dline0000, m3m2m1m0, 0);
        dsum031 = Q6_Ww_vrmpy_WubRbI(dline0000, m3m2m1m0, 1);
        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline0004, m6m5m4, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline0004, m6m5m4, 1);

        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline1000, m10m9m8m7, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline1000, m10m9m8m7, 1);
        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline1004, m13m12m11, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline1004, m13m12m11, 1);

        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline2000, m17m16m15m14, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline2000, m17m16m15m14, 1);
        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline2004, m20m19m18, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline2004, m20m19m18, 1);

        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline3000, m24m23m22m21, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline3000, m24m23m22m21, 1);
        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline3004, m27m26m25, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline3004, m27m26m25, 1);

        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline4000, m31m30m29m28, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline4000, m31m30m29m28, 1);
        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline4004, m34m33m32, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline4004, m34m33m32, 1);

        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline5000, m38m37m36m35, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline5000, m38m37m36m35, 1);
        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline5004, m41m40m39, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline5004, m41m40m39, 1);

        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline6000, m45m44m43m42, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline6000, m45m44m43m42, 1);
        dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline6004, m48m47m46, 0);
        dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline6004, m48m47m46, 1);

        ssum31 = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum031),
                                      Q6_V_lo_W(dsum031),
                                      shift);
        ssum20 = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum020),
                                      Q6_V_lo_W(dsum020),
                                      shift);
        sout01 = Q6_Vub_vsat_VhVh(ssum31, ssum20);
        sout00 = Q6_V_vlalign_VVI(sout01, sout01p, 3);
        *optr0++ = sout00;

        sline0000 = sline0128;
        sline1000 = sline1128;
        sline2000 = sline2128;
        sline3000 = sline3128;
        sline4000 = sline4128;
        sline5000 = sline5128;
        sline6000 = sline6128;

        sout01p = sout01;
    }

    // Unroll once to avoid out-of-boundary load.
    sline0004 = Q6_V_valign_VVI(sline0128, sline0000, 4);
    sline0008 = Q6_V_valign_VVR(sline0128, sline0000, 8);
    sline1004 = Q6_V_valign_VVI(sline1128, sline1000, 4);
    sline1008 = Q6_V_valign_VVR(sline1128, sline1000, 8);
    sline2004 = Q6_V_valign_VVI(sline2128, sline2000, 4);
    sline2008 = Q6_V_valign_VVR(sline2128, sline2000, 8);
    sline3004 = Q6_V_valign_VVI(sline3128, sline3000, 4);
    sline3008 = Q6_V_valign_VVR(sline3128, sline3000, 8);
    sline4004 = Q6_V_valign_VVI(sline4128, sline4000, 4);
    sline4008 = Q6_V_valign_VVR(sline4128, sline4000, 8);
    sline5004 = Q6_V_valign_VVI(sline5128, sline5000, 4);
    sline5008 = Q6_V_valign_VVR(sline5128, sline5000, 8);
    sline6004 = Q6_V_valign_VVI(sline6128, sline6000, 4);
    sline6008 = Q6_V_valign_VVR(sline6128, sline6000, 8);

    dline0000 = Q6_W_vcombine_VV(sline0004, sline0000);
    dline0004 = Q6_W_vcombine_VV(sline0008, sline0004);
    dline1000 = Q6_W_vcombine_VV(sline1004, sline1000);
    dline1004 = Q6_W_vcombine_VV(sline1008, sline1004);
    dline2000 = Q6_W_vcombine_VV(sline2004, sline2000);
    dline2004 = Q6_W_vcombine_VV(sline2008, sline2004);
    dline3000 = Q6_W_vcombine_VV(sline3004, sline3000);
    dline3004 = Q6_W_vcombine_VV(sline3008, sline3004);
    dline4000 = Q6_W_vcombine_VV(sline4004, sline4000);
    dline4004 = Q6_W_vcombine_VV(sline4008, sline4004);
    dline5000 = Q6_W_vcombine_VV(sline5004, sline5000);
    dline5004 = Q6_W_vcombine_VV(sline5008, sline5004);
    dline6000 = Q6_W_vcombine_VV(sline6004, sline6000);
    dline6004 = Q6_W_vcombine_VV(sline6008, sline6004);

    dsum020 = Q6_Ww_vrmpy_WubRbI(dline0000, m3m2m1m0, 0);
    dsum031 = Q6_Ww_vrmpy_WubRbI(dline0000, m3m2m1m0, 1);
    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline0004, m6m5m4, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline0004, m6m5m4, 1);

    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline1000, m10m9m8m7, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline1000, m10m9m8m7, 1);
    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline1004, m13m12m11, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline1004, m13m12m11, 1);

    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline2000, m17m16m15m14, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline2000, m17m16m15m14, 1);
    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline2004, m20m19m18, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline2004, m20m19m18, 1);

    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline3000, m24m23m22m21, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline3000, m24m23m22m21, 1);
    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline3004, m27m26m25, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline3004, m27m26m25, 1);

    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline4000, m31m30m29m28, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline4000, m31m30m29m28, 1);
    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline4004, m34m33m32, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline4004, m34m33m32, 1);

    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline5000, m38m37m36m35, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline5000, m38m37m36m35, 1);
    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline5004, m41m40m39, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline5004, m41m40m39, 1);

    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline6000, m45m44m43m42, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline6000, m45m44m43m42, 1);
    dsum020 = Q6_Ww_vrmpyacc_WwWubRbI(dsum020, dline6004, m48m47m46, 0);
    dsum031 = Q6_Ww_vrmpyacc_WwWubRbI(dsum031, dline6004, m48m47m46, 1);

    ssum31 = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum031),
                                  Q6_V_lo_W(dsum031),
                                  shift);
    ssum20 = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum020),
                                  Q6_V_lo_W(dsum020),
                                  shift);
    sout01 = Q6_Vub_vsat_VhVh(ssum31, ssum20);
    sout00 = Q6_V_vlalign_VVI(sout01, sout01p, 3);
    *optr0++ = sout00;
}

int32_t qhdsp_hvx_conv7x7_ab(
    uint8_t *restrict input,
    int32_t           stride_i,
    uint32_t          width,
    uint32_t          height,
    int8_t *restrict  mask,
    uint32_t          shift,
    uint8_t *restrict output,
    int32_t           stride_o)
{
    if ((input == NULL) || (mask == NULL) || (output == NULL) || (height < 7)
        || ((uint32_t) input & (VLEN-1)) || ((uint32_t) output & (VLEN-1))
        || (stride_i & (VLEN-1)) || (width & (VLEN-1)) || (stride_o & (VLEN-1)))
    {
        return -1;
    }

    uint32_t length = height - 6;
    uint8_t *l2fetch_addr = input + 7 * stride_i;

    // Fetch first 7 rows
    l2fetch(input, stride_i, width, 7, 1);

    input += 3 * stride_i;
    output += 3 * stride_o;

    for (uint32_t i = 0; i < length; ++i)
    {
        if (i + 1 < length)
        {
            l2fetch(l2fetch_addr, stride_i, width, 1, 0);
        }

        qhdsp_hvx_conv7x7_ab_perrow(input, stride_i, width, mask,
                                    shift, output, stride_o);

        input += stride_i;
        output += stride_o;
        l2fetch_addr += stride_i;
    }

    return 0;
}
