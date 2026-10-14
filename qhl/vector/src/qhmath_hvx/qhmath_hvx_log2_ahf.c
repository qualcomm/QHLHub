/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_log2_ahf.c

@brief
    HVX function that computes the log2 function and stores in
    16-bit float output array.

    Function prototype
        int32_t qhmath_hvx_log2_ahf(__fp16 *restrict input,
                                  __fp16 *restrict output,
                                  uint32_t size)

    Reference C code

       See qhmath_log2_f.S

=============================================================================**/

#if __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79

#include <stddef.h>
#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

#define   e9       0x2C81 //  0.0703768
#define   e8       0xAF5F // -0.115146
#define   e7       0x2F79 //  0.11677
#define   e6       0xAFF3 // -0.124201
#define   e5       0x308F //  0.142493
#define   e4       0xB155 //  -0.166681
#define   e3       0x3266 //  0.200007
#define   e2       0xB400 //  -0.25
#define   e1       0x3555 //  0.333333
#define   e0       0xB800 //  -0.5

#define  ONE        0x3C00    // 1.0
#define  TWO        0x4000    // 2.0
#define  SQRTH      0x39A8    // 0.707107  sqrt(2)/2
#define  LOG2E1     0x3715    //  0.442695
#define  MASK_EXP   0x83FF
#define  MASK_MANT  0x3800

int32_t qhmath_hvx_log2_ahf(__fp16 *restrict input, __fp16 *restrict output, uint32_t size)
{
    /* Check input arguments. Return error status if some argument has invalid value */
    if ((input == 0) || (output == 0) || (size == 0))
    {
        return -1;
    }

    /* Assign address from input and output arrays */
    HVX_Vector *iptr1 = (HVX_Vector *) input;
    HVX_UVector *optr = (HVX_UVector *)output;

    HVX_Vector qf16e_v;
    HVX_Vector e_v;
    HVX_Vector z_qf16_v;
    HVX_Vector x_v;
    HVX_Vector x_qf16_v;
    HVX_Vector y_v;
    HVX_Vector tmp_v = Q6_Vh_vsplat_R(LOG2E1);
    HVX_Vector tmp_e_v;
    HVX_Vector zero_v = Q6_V_vzero();
    HVX_Vector sqrth = Q6_Vh_vsplat_R(SQRTH);
    HVX_Vector log2e1 = Q6_Vqf16_vadd_VhfVhf(tmp_v, zero_v);
    HVX_Vector one = Q6_Vh_vsplat_R(ONE);
    HVX_Vector two = Q6_Vh_vsplat_R(TWO);
    HVX_Vector mask_exp = Q6_Vh_vsplat_R(MASK_EXP);
    HVX_Vector mask_mant = Q6_Vh_vsplat_R(MASK_MANT);
    HVX_Vector E_const;
    HVX_VectorPred q;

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

            // frexp(x)
            // x >> 10
            e_v =  Q6_Vuh_vlsr_VuhR(sline1, 10);
            // e_v && 0x1F
            tmp_v = Q6_Vh_vsplat_R(0x001F);
            e_v =  Q6_V_vand_VV(e_v, tmp_v);
            // minus offset -14
            tmp_v = Q6_Vh_vsplat_R(0x000E);
            e_v = Q6_Vh_vsub_VhVh(e_v, tmp_v);
            // int e

            // calculating f part
            x_v = Q6_V_vand_VV(sline1, mask_exp);
            x_v = Q6_V_vor_VV(x_v, mask_mant);

            // if (sqrth > x)
            // {
            //    e = e - 1
            //    x = 2.0 * x
            // }
            q = Q6_Q_vcmp_gt_VhfVhf(sqrth, x_v);
            //    e = e-1
            tmp_v = Q6_Vh_vsplat_R(0x0001);
            tmp_e_v = Q6_Vh_vsub_VhVh(e_v, tmp_v);
            e_v = Q6_V_vmux_QVV(q, tmp_e_v, e_v);
            tmp_v = Q6_Vqf16_vmpy_VhfVhf(x_v, two);
            x_qf16_v = Q6_Vqf16_vadd_VhfVhf(x_v, zero_v);
            x_qf16_v = Q6_V_vmux_QVV(q, tmp_v, x_qf16_v);
            // x = x - 1.0;
            x_qf16_v = Q6_Vqf16_vsub_Vqf16Vhf(x_qf16_v, one);
            //    z = x * x;
            z_qf16_v = Q6_Vqf16_vmpy_Vqf16Vqf16(x_qf16_v, x_qf16_v);
            x_v = Q6_Vhf_equals_Vqf16(x_qf16_v);
            // log(x+1) approximation
            //    y = E8 + E9 * x;
            E_const = Q6_Vh_vsplat_R(e9);
            y_v = Q6_Vqf16_vmpy_VhfVhf(E_const, x_v);
            E_const = Q6_Vh_vsplat_R(e8);
            y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);
            //    y = E7 + y * x;
            E_const = Q6_Vh_vsplat_R(e7);
            y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
            y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);
            //    y = E6 + y * x;
            E_const = Q6_Vh_vsplat_R(e6);
            y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
            y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);
            //    y = E5 + y * x;
            E_const = Q6_Vh_vsplat_R(e5);
            y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
            y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);
            //    y = E4 + y * x;
            E_const = Q6_Vh_vsplat_R(e4);
            y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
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
            //    y = y * x * z;
            y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
            y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, z_qf16_v);
            //    y += E0 * z;
            E_const = Q6_Vh_vsplat_R(e0);
            E_const = Q6_Vqf16_vadd_VhfVhf(E_const, zero_v);
            tmp_v = Q6_Vqf16_vmpy_Vqf16Vqf16(E_const, z_qf16_v);
            y_v = Q6_Vqf16_vadd_Vqf16Vqf16(y_v, tmp_v);
            // cast (float)e
            // z = y * log2e1;          //log2(x) = loge x / loge2 = loge x * log2 e
            // z += x * log2e1;
            // z += y  ;
            // z += x  ;
            // fe = (float) e;
            // z += fe;
            z_qf16_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, log2e1);
            tmp_v = Q6_Vqf16_vmpy_Vqf16Vqf16(x_qf16_v, log2e1);
            z_qf16_v = Q6_Vqf16_vadd_Vqf16Vqf16(z_qf16_v, tmp_v);
            z_qf16_v = Q6_Vqf16_vadd_Vqf16Vqf16(z_qf16_v, y_v);
            z_qf16_v = Q6_Vqf16_vadd_Vqf16Vqf16(z_qf16_v, x_qf16_v);
            qf16e_v = vqf16_from_int(e_v);
            z_qf16_v = Q6_Vqf16_vadd_Vqf16Vqf16(z_qf16_v, qf16e_v);
            *optr++ = Q6_Vhf_equals_Vqf16(z_qf16_v);
            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr1, VLEN) && leftover == 0 ? sline1p : *iptr1++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        // frexp(x)
        // x >> 10
        e_v =  Q6_Vuh_vlsr_VuhR(sline1, 10);
        // e_v && 0x1F
        tmp_v = Q6_Vh_vsplat_R(0x001F);
        e_v =  Q6_V_vand_VV(e_v, tmp_v);
        // minus offset -14
        tmp_v = Q6_Vh_vsplat_R(0x000E);
        e_v = Q6_Vh_vsub_VhVh(e_v, tmp_v);
        // int e

        // calculating f part
        x_v = Q6_V_vand_VV(sline1, mask_exp);
        x_v = Q6_V_vor_VV(x_v, mask_mant);

        // if (sqrth > x)
        // {
        //    e = e - 1
        //    x = 2.0 * x
        // }
        q = Q6_Q_vcmp_gt_VhfVhf(sqrth, x_v);
        //    e = e-1
        tmp_v = Q6_Vh_vsplat_R(0x0001);
        tmp_e_v = Q6_Vh_vsub_VhVh(e_v, tmp_v);
        e_v = Q6_V_vmux_QVV(q, tmp_e_v, e_v);
        tmp_v = Q6_Vqf16_vmpy_VhfVhf(x_v, two);
        x_qf16_v = Q6_Vqf16_vadd_VhfVhf(x_v, zero_v);
        x_qf16_v = Q6_V_vmux_QVV(q, tmp_v, x_qf16_v);
        // x = x - 1.0;
        x_qf16_v = Q6_Vqf16_vsub_Vqf16Vhf(x_qf16_v, one);
        //    z = x * x;
        z_qf16_v = Q6_Vqf16_vmpy_Vqf16Vqf16(x_qf16_v, x_qf16_v);
        x_v = Q6_Vhf_equals_Vqf16(x_qf16_v);
        // log(x+1) approximation is ready
        //    y = E8 + E9 * x;
        E_const = Q6_Vh_vsplat_R(e9);
        y_v = Q6_Vqf16_vmpy_VhfVhf(E_const, x_v);
        E_const = Q6_Vh_vsplat_R(e8);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);
        //    y = E7 + y * x;
        E_const = Q6_Vh_vsplat_R(e7);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);
        //    y = E6 + y * x;
        E_const = Q6_Vh_vsplat_R(e6);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);
        //    y = E5 + y * x;
        E_const = Q6_Vh_vsplat_R(e5);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);
        //    y = E4 + y * x;
        E_const = Q6_Vh_vsplat_R(e4);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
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
        //    y = y * x * z;
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, z_qf16_v);
        //    y += E0 * z;
        E_const = Q6_Vh_vsplat_R(e0);
        E_const = Q6_Vqf16_vadd_VhfVhf(E_const, zero_v);
        tmp_v = Q6_Vqf16_vmpy_Vqf16Vqf16(E_const, z_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vqf16(y_v, tmp_v);
        // cast (float)e
        // z = y * log2e1;          //log2(x) = loge x / loge2 = loge x * log2 e
        // z += x * log2e1;
        // z += y  ;
        // z += x  ;
        // fe = (float) e;
        // z += fe;
        z_qf16_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, log2e1);
        tmp_v = Q6_Vqf16_vmpy_Vqf16Vqf16(x_qf16_v, log2e1);
        z_qf16_v = Q6_Vqf16_vadd_Vqf16Vqf16(z_qf16_v, tmp_v);
        z_qf16_v = Q6_Vqf16_vadd_Vqf16Vqf16(z_qf16_v, y_v);
        z_qf16_v = Q6_Vqf16_vadd_Vqf16Vqf16(z_qf16_v, x_qf16_v);
        qf16e_v = vqf16_from_int(e_v);
        z_qf16_v = Q6_Vqf16_vadd_Vqf16Vqf16(z_qf16_v, qf16e_v);
        *optr++ = Q6_Vhf_equals_Vqf16(z_qf16_v);

        sline1p = sline1c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr1, leftover_size, VLEN)
                   ? sline1p
                   : *iptr1++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        // frexp(x)
        // x >> 10
        e_v =  Q6_Vuh_vlsr_VuhR(sline1, 10);
        // e_v && 0x1F
        tmp_v = Q6_Vh_vsplat_R(0x001F);
        e_v =  Q6_V_vand_VV(e_v, tmp_v);
        // minus offset -14
        tmp_v = Q6_Vh_vsplat_R(0x000E);
        e_v = Q6_Vh_vsub_VhVh(e_v, tmp_v);
        // int e

        // calculating f part
        x_v = Q6_V_vand_VV(sline1, mask_exp);
        x_v = Q6_V_vor_VV(x_v, mask_mant);

        // if (sqrth > x)
        // {
        //    e = e - 1
        //    x = 2.0 * x
        // }
        q = Q6_Q_vcmp_gt_VhfVhf(sqrth, x_v);
        //    e = e-1
        tmp_v = Q6_Vh_vsplat_R(0x0001);
        tmp_e_v = Q6_Vh_vsub_VhVh(e_v, tmp_v);
        e_v = Q6_V_vmux_QVV(q, tmp_e_v, e_v);
        tmp_v = Q6_Vqf16_vmpy_VhfVhf(x_v, two);
        x_qf16_v = Q6_Vqf16_vadd_VhfVhf(x_v, zero_v);
        x_qf16_v = Q6_V_vmux_QVV(q, tmp_v, x_qf16_v);
        // x = x - 1.0;
        x_qf16_v = Q6_Vqf16_vsub_Vqf16Vhf(x_qf16_v, one);
        //    z = x * x;
        z_qf16_v = Q6_Vqf16_vmpy_Vqf16Vqf16(x_qf16_v, x_qf16_v);
        x_v = Q6_Vhf_equals_Vqf16(x_qf16_v);
        // log(x+1) approximation is ready
        //    y = E8 + E9 * x;
        E_const = Q6_Vh_vsplat_R(e9);
        y_v = Q6_Vqf16_vmpy_VhfVhf(E_const, x_v);
        E_const = Q6_Vh_vsplat_R(e8);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);
        //    y = E7 + y * x;
        E_const = Q6_Vh_vsplat_R(e7);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);
        //    y = E6 + y * x;
        E_const = Q6_Vh_vsplat_R(e6);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);
        //    y = E5 + y * x;
        E_const = Q6_Vh_vsplat_R(e5);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vhf(y_v, E_const);
        //    y = E4 + y * x;
        E_const = Q6_Vh_vsplat_R(e4);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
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
        //    y = y * x * z;
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, x_qf16_v);
        y_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, z_qf16_v);
        //    y += E0 * z;
        E_const = Q6_Vh_vsplat_R(e0);
        E_const = Q6_Vqf16_vadd_VhfVhf(E_const, zero_v);
        tmp_v = Q6_Vqf16_vmpy_Vqf16Vqf16(E_const, z_qf16_v);
        y_v = Q6_Vqf16_vadd_Vqf16Vqf16(y_v, tmp_v);
        // cast (float)e
        // z = y * log2e1;          //log2(x) = loge x / loge2 = loge x * log2 e
        // z += x * log2e1;
        // z += y  ;
        // z += x  ;
        // fe = (float) e;
        // z += fe;
        z_qf16_v = Q6_Vqf16_vmpy_Vqf16Vqf16(y_v, log2e1);
        tmp_v = Q6_Vqf16_vmpy_Vqf16Vqf16(x_qf16_v, log2e1);
        z_qf16_v = Q6_Vqf16_vadd_Vqf16Vqf16(z_qf16_v, tmp_v);
        z_qf16_v = Q6_Vqf16_vadd_Vqf16Vqf16(z_qf16_v, y_v);
        z_qf16_v = Q6_Vqf16_vadd_Vqf16Vqf16(z_qf16_v, x_qf16_v);
        qf16e_v = vqf16_from_int(e_v);
        z_qf16_v = Q6_Vqf16_vadd_Vqf16Vqf16(z_qf16_v, qf16e_v);
        y_v = Q6_Vhf_equals_Vqf16(z_qf16_v);
        vstu_variable(optr, leftover_size, y_v);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79 */
