/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_exp10_ahf.c

@brief
    HVX function that computes the exponent 10^(x) function and stores in
    16-bit float output array.

    Function prototype
        int32_t qhmath_hvx_exp10_vf(__fp16 *restrict input,
                                  __fp16 *restrict output,
                                  uint32_t size)

    Reference C code

       See qhmath_exp_f.S

=============================================================================**/

#if __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79

#include <stddef.h>
#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

#define  e5         0x32A0     // 0.206322
#define  e4         0x3851     // 0.542025
#define  e3         0x3CAF     // 1.17129
#define  e2         0x4012     // 2.03465
#define  e1         0x414D     // 2.65095
#define  e0         0x409B     // 2.30259

#define  LOG102     0x34D1    // 0.3010299956639812
#define  LOG210     0x42A5    // 3.32193 3.321928094887362


int32_t qhmath_hvx_exp10_ahf(__fp16 *restrict input, __fp16 *restrict output, uint32_t size)
{
    /* Check input arguments. Return error status if some argument has invalid value */
    if ((input == 0) || (output == 0) || (size == 0))
    {
        return -1;
    }

    /* Assign address from input and output arrays */
    HVX_Vector *iptr1 = (HVX_Vector *) input;
    HVX_UVector *optr = (HVX_UVector *)output;

    HVX_Vector x_v;
    HVX_Vector x_qf16_v;
    HVX_Vector y_v;
    HVX_Vector k_v;
    HVX_Vector f_v;
    HVX_Vector tmp_v;
    HVX_Vector log210 = Q6_Vh_vsplat_R(LOG210);
    HVX_Vector log102 = Q6_Vh_vsplat_R(LOG102);
    HVX_Vector E_const;
    HVX_Vector zero_v = Q6_V_vzero();
    HVX_Vector ldexpf;

    HVX_Vector sline1p, sline1c, sline1;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 63;
    int32_t vectors_in_rounddown = size / 64;
    int32_t leftover_size = leftover * sizeof(__fp16);

    sline1p = *iptr1++;

    for (int32_t i = vectors_in_rounddown - 1; i > 0; i -= BLOCK_SIZE)
    {
        block = Q6_R_min_RR(i, BLOCK_SIZE);
        l2fetch_block = Q6_R_min_RR(i - L2FETCH_AHEAD, BLOCK_SIZE);

        if (l2fetch_block > 0)
        {
            l2fetch(iptr1 + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
        }

        for (int32_t j = 0; j < block; ++j)
        {
            sline1c = *iptr1++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

            // 1) clipping + uint input
            //        if (x > MAXLOG)
            //            return (MAXNUM);
            //        if (x < MINLOG)
            //            return (0.0);

            // 2) round to int
            //    k = (int) (x * log210);
            //    f = (float) k;
            //        k = Q6_R_convert_sf2w_R(log210 * x); //f = floorf( log210 * x + 0.5);
            //        f = Q6_R_convert_w2sf_R(k);         //k = (int)f;

            tmp_v = Q6_Vqf16_vmpy_VhfVhf(log210, sline1);
            tmp_v = Q6_Vhf_equals_Vqf16(tmp_v);

            k_v = Q6_Vh_vfloor_VhfVhf(tmp_v, &f_v);

            x_qf16_v = Q6_Vqf16_vadd_VhfVhf(sline1, zero_v);

            //    x = x - f * log102;
            tmp_v = Q6_Vqf16_vmpy_VhfVhf(f_v, log102);
            x_qf16_v = Q6_Vqf16_vsub_Vqf16Vqf16(x_qf16_v, tmp_v);

            x_v = Q6_Vhf_equals_Vqf16(x_qf16_v);

            //    y = E4 + E5 * x;
            E_const = Q6_Vh_vsplat_R(e5);
            y_v = Q6_Vqf16_vmpy_VhfVhf(E_const, x_v);
            E_const = Q6_Vh_vsplat_R(e4);
            y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

            //    y = E3 + y * x;
            E_const = Q6_Vh_vsplat_R(e3);
            y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
            y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

            //    y = E2 + y * x;
            E_const = Q6_Vh_vsplat_R(e2);
            y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
            y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

            //    y = E1 + y * x;
            E_const = Q6_Vh_vsplat_R(e1);
            y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
            y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

            //    y = E0 + y * x;
            E_const = Q6_Vh_vsplat_R(e0);
            y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
            y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

            //    y = y*x + 1.0;
            y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
            E_const = Q6_Vh_vsplat_R(0x3C00);
            y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

            //insert exponents
            //        y = ldexpf(y, k);
            //    y_v += k_v; // qf32
            // modify exponent
            y_v = Q6_Vhf_equals_Vqf16(y_v);

            ldexpf = k_v;
            ldexpf = Q6_Vh_vasl_VhR(ldexpf, 0x000A);   // ldexpf <<= 10;
            y_v = Q6_Vh_vadd_VhVh(y_v, ldexpf);    //y_v += ldexpf;

            *optr++ = y_v;
            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr1, VLEN) && leftover == 0 ? sline1p : *iptr1++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        // 1) clipping + uint input
        //        if (x > MAXLOG)
        //            return (MAXNUM);
        //        if (x < MINLOG)
        //            return (0.0);

        // 2) round to int
        //    k = (int) (x * log210);
        //    f = (float) k;
        //        k = Q6_R_convert_sf2w_R(log210 * x); //f = floorf( log210 * x + 0.5);
        //        f = Q6_R_convert_w2sf_R(k);         //k = (int)f;

        tmp_v = Q6_Vqf16_vmpy_VhfVhf(log210, sline1);
        tmp_v = Q6_Vhf_equals_Vqf16(tmp_v);

        k_v = Q6_Vh_vfloor_VhfVhf(tmp_v, &f_v);

        x_qf16_v = Q6_Vqf16_vadd_VhfVhf(sline1, zero_v);

        //    x = x - f * log102;
        tmp_v = Q6_Vqf16_vmpy_VhfVhf(f_v, log102);
        x_qf16_v = Q6_Vqf16_vsub_Vqf16Vqf16(x_qf16_v, tmp_v);

        x_v = Q6_Vhf_equals_Vqf16(x_qf16_v);

        //    y = E4 + E5 * x;
        E_const = Q6_Vh_vsplat_R(e5);
        y_v = Q6_Vqf16_vmpy_VhfVhf(E_const, x_v);
        E_const = Q6_Vh_vsplat_R(e4);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

        //    y = E3 + y * x;
        E_const = Q6_Vh_vsplat_R(e3);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

        //    y = E2 + y * x;
        E_const = Q6_Vh_vsplat_R(e2);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

        //    y = E1 + y * x;
        E_const = Q6_Vh_vsplat_R(e1);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

        //    y = E0 + y * x;
        E_const = Q6_Vh_vsplat_R(e0);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

        //    y = y*x + 1.0;
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        E_const = Q6_Vh_vsplat_R(0x3C00);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

        //insert exponents
        //        y = ldexpf(y, k);
        //    y_v += k_v; // qf32
        // modify exponent
        y_v = Q6_Vhf_equals_Vqf16(y_v);

        ldexpf = k_v;
        ldexpf = Q6_Vh_vasl_VhR(ldexpf, 0x000A);   // ldexpf <<= 10;
        y_v = Q6_Vh_vadd_VhVh(y_v, ldexpf);    //y_v += ldexpf;

        *optr++ = y_v;
        sline1p = sline1c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr1, leftover_size, VLEN)
                   ? sline1p
                   : *iptr1++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        // 1) clipping + uint input
        //        if (x > MAXLOG)
        //            return (MAXNUM);
        //        if (x < MINLOG)
        //            return (0.0);

        // 2) round to int
        //    k = (int) (x * log210);
        //    f = (float) k;
        //        k = Q6_R_convert_sf2w_R(log210 * x); //f = floorf( log210 * x + 0.5);
        //        f = Q6_R_convert_w2sf_R(k);         //k = (int)f;

        tmp_v = Q6_Vqf16_vmpy_VhfVhf(log210, sline1);
        tmp_v = Q6_Vhf_equals_Vqf16(tmp_v);

        k_v = Q6_Vh_vfloor_VhfVhf(tmp_v, &f_v);

        x_qf16_v = Q6_Vqf16_vadd_VhfVhf(sline1, zero_v);

        //    x = x - f * log102;
        tmp_v = Q6_Vqf16_vmpy_VhfVhf(f_v, log102);
        x_qf16_v = Q6_Vqf16_vsub_Vqf16Vqf16(x_qf16_v, tmp_v);

        x_v = Q6_Vhf_equals_Vqf16(x_qf16_v);

        //    y = E4 + E5 * x;
        E_const = Q6_Vh_vsplat_R(e5);
        y_v = Q6_Vqf16_vmpy_VhfVhf(E_const, x_v);
        E_const = Q6_Vh_vsplat_R(e4);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

        //    y = E3 + y * x;
        E_const = Q6_Vh_vsplat_R(e3);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

        //    y = E2 + y * x;
        E_const = Q6_Vh_vsplat_R(e2);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

        //    y = E1 + y * x;
        E_const = Q6_Vh_vsplat_R(e1);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

        //    y = E0 + y * x;
        E_const = Q6_Vh_vsplat_R(e0);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

        //    y = y*x + 1.0;
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        E_const = Q6_Vh_vsplat_R(0x3C00);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);

        //insert exponents
        //        y = ldexpf(y, k);
        //    y_v += k_v; // qf32
        // modify exponent
        y_v = Q6_Vhf_equals_Vqf16(y_v);

        ldexpf = k_v;
        ldexpf = Q6_Vh_vasl_VhR(ldexpf, 0x000A);   // ldexpf <<= 10;
        y_v = Q6_Vh_vadd_VhVh(y_v, ldexpf);    //y_v += ldexpf;

        vstu_variable(optr, leftover_size, y_v);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79 */
