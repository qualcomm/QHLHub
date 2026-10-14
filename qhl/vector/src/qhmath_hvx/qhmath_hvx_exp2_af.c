/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_exp2_af.c

@brief
    HVX function that computes the exponent 2^(x) function and stores in
    32-bit float output array.

    Function prototype
        int32_t qhmath_hvx_exp2_af(float *restrict input,
                                  float *restrict output,
                                  uint32_t size)

    Reference C code

       See qhmath_exp2_f.S

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>
#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

#define  e5         0x3920FDDE     // 0.000153534
#define  e4         0x3AAF9F29     // 0.00133989
#define  e3         0x3C1D96A6     // 0.00961844
#define  e2         0x3D635774     // 0.0555033
#define  e1         0x3E75FDEE     // 0.240226
#define  e0         0x3F317218     // 0.693147

#define HALF        0x3F000000     // 0.5
#define ONE         0x3F800000     // 1.0


int32_t qhmath_hvx_exp2_af(float *restrict input, float *restrict output, uint32_t size)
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
    HVX_Vector x_qf32_v;
    HVX_Vector y_v;
    HVX_Vector k_v;
    HVX_Vector f_v;
    HVX_Vector E_const;
    HVX_Vector zero_v = Q6_V_vzero();
    HVX_Vector one_sf = Q6_V_vsplat_R(ONE);
    HVX_Vector one_w = Q6_V_vsplat_R(0x00000001);
    HVX_Vector half_sf = Q6_V_vsplat_R(HALF);
    HVX_Vector temp_qf32_v;
    HVX_VectorPred qlarger;

    HVX_Vector sline1p, sline1c, sline1;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 31;
    int32_t vectors_in_rounddown = size / 32;
    int32_t leftover_size = leftover * sizeof(float);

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
            //    k = (int) (x );
            //    f = (float) k;
            //        k = Q6_R_convert_sf2w_R(x);         // f = floorf(x + 0.5);
            //        f = Q6_R_convert_w2sf_R(k);         //k = (int)f;

            k_v = Q6_Vw_vfloor_VsfVsf(sline1, &f_v);

            x_qf32_v = Q6_Vqf32_vadd_VsfVsf(sline1, zero_v);

            //    x = x - f;
            x_qf32_v = Q6_Vqf32_vsub_Vqf32Vsf(x_qf32_v, f_v);
            //    if (x > 0.5)
            x_v = Q6_Vsf_equals_Vqf32(x_qf32_v);
            qlarger = Q6_Q_vcmp_gt_VsfVsf(x_v, half_sf);
                    // k += 1;
            k_v =  Q6_Vw_condacc_QVwVw(qlarger, k_v, one_w);
                    // x -= 1.0;
            temp_qf32_v = Q6_Vqf32_vsub_Vqf32Vsf(x_qf32_v, one_sf);
            x_v =  Q6_V_vmux_QVV(qlarger, Q6_Vsf_equals_Vqf32(temp_qf32_v), Q6_Vsf_equals_Vqf32(x_qf32_v));

            //    y = E4 + E5 * x;
            E_const = Q6_V_vsplat_R(e5);
            y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(E_const, x_v));
            E_const = Q6_V_vsplat_R(e4);
            y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

            //    y = E3 + y * x;
            E_const = Q6_V_vsplat_R(e3);
            y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(y_v, x_v));
            y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

            //    y = E2 + y * x;
            E_const = Q6_V_vsplat_R(e2);
            y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(y_v, x_v));
            y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

            //    y = E1 + y * x;
            E_const = Q6_V_vsplat_R(e1);
            y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(y_v, x_v));
            y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

            //    y = E0 + y * x;
            E_const = Q6_V_vsplat_R(e0);
            y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(y_v, x_v));
            y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

            //    y = 1.0 + y * x;
            y_v = Q6_Vqf32_vmpy_VsfVsf(y_v, x_v);
            E_const = Q6_V_vsplat_R(0x3f800000);
            y_v = Q6_Vqf32_vadd_Vqf32Vsf(y_v, E_const);

            //insert exponents
            //        y = ldexpf(y, k);
            //    y_v += k_v; // qf32
            // modify exponent
            y_v = Q6_Vsf_equals_Vqf32(y_v);

            // add k_v to the exponent of y_v
            HVX_Vector y_v_exponent = Q6_Vw_vasl_VwR(y_v, 1);

            y_v_exponent = Q6_Vuw_vlsr_VuwR(y_v_exponent, 24);

            y_v_exponent = Q6_Vw_vadd_VwVw(k_v, y_v_exponent);

            // exponent cannot be negative; if overflow is detected, result is set to zero
            HVX_VectorPred qy_v_negative_exponent = Q6_Q_vcmp_gt_VwVw(zero_v, y_v_exponent);

            y_v = Q6_Vw_vaslacc_VwVwR(y_v, k_v, 23);

            y_v = Q6_V_vmux_QVV(qy_v_negative_exponent, zero_v, y_v);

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
        //    k = (int) (x );
        //    f = (float) k;
        //        k = Q6_R_convert_sf2w_R(x);         // f = floorf(x + 0.5);
        //        f = Q6_R_convert_w2sf_R(k);         //k = (int)f;

        k_v = Q6_Vw_vfloor_VsfVsf(sline1, &f_v);

        x_qf32_v = Q6_Vqf32_vadd_VsfVsf(sline1, zero_v);

        //    x = x - f;
        x_qf32_v = Q6_Vqf32_vsub_Vqf32Vsf(x_qf32_v, f_v);
        //    if (x > 0.5)
        x_v = Q6_Vsf_equals_Vqf32(x_qf32_v);
        qlarger = Q6_Q_vcmp_gt_VsfVsf(x_v, half_sf);
                // k += 1;
        k_v =  Q6_Vw_condacc_QVwVw(qlarger, k_v, one_w);
                // x -= 1.0;
        temp_qf32_v = Q6_Vqf32_vsub_Vqf32Vsf(x_qf32_v, one_sf);
        x_v =  Q6_V_vmux_QVV(qlarger, Q6_Vsf_equals_Vqf32(temp_qf32_v), Q6_Vsf_equals_Vqf32(x_qf32_v));

        //    y = E4 + E5 * x;
        E_const = Q6_V_vsplat_R(e5);
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(E_const, x_v));
        E_const = Q6_V_vsplat_R(e4);
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

        //    y = E3 + y * x;
        E_const = Q6_V_vsplat_R(e3);
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(y_v, x_v));
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

        //    y = E2 + y * x;
        E_const = Q6_V_vsplat_R(e2);
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(y_v, x_v));
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

        //    y = E1 + y * x;
        E_const = Q6_V_vsplat_R(e1);
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(y_v, x_v));
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

        //    y = E0 + y * x;
        E_const = Q6_V_vsplat_R(e0);
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(y_v, x_v));
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

        //    y = 1.0 + y * x;
        y_v = Q6_Vqf32_vmpy_VsfVsf(y_v, x_v);
        E_const = Q6_V_vsplat_R(0x3f800000);
        y_v = Q6_Vqf32_vadd_Vqf32Vsf(y_v, E_const);

        //insert exponents
        //        y = ldexpf(y, k);
        //    y_v += k_v; // qf32
        // modify exponent
        y_v = Q6_Vsf_equals_Vqf32(y_v);


        // add k_v to the exponent of y_v
        HVX_Vector y_v_exponent = Q6_Vw_vasl_VwR(y_v, 1);

        y_v_exponent = Q6_Vuw_vlsr_VuwR(y_v_exponent, 24);

        y_v_exponent = Q6_Vw_vadd_VwVw(k_v, y_v_exponent);

        // exponent cannot be negative; if overflow is detected, result is set to zero
        HVX_VectorPred qy_v_negative_exponent = Q6_Q_vcmp_gt_VwVw(zero_v, y_v_exponent);

        y_v = Q6_Vw_vaslacc_VwVwR(y_v, k_v, 23);

        y_v = Q6_V_vmux_QVV(qy_v_negative_exponent, zero_v, y_v);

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
        //    k = (int) (x );
        //    f = (float) k;
        //        k = Q6_R_convert_sf2w_R(x);         // f = floorf(x + 0.5);
        //        f = Q6_R_convert_w2sf_R(k);         //k = (int)f;

        k_v = Q6_Vw_vfloor_VsfVsf(sline1, &f_v);

        x_qf32_v = Q6_Vqf32_vadd_VsfVsf(sline1, zero_v);

        //    x = x - f;
        x_qf32_v = Q6_Vqf32_vsub_Vqf32Vsf(x_qf32_v, f_v);
        //    if (x > 0.5)
        x_v = Q6_Vsf_equals_Vqf32(x_qf32_v);
        qlarger = Q6_Q_vcmp_gt_VsfVsf(x_v, half_sf);
                // k += 1;
        k_v =  Q6_Vw_condacc_QVwVw(qlarger, k_v, one_w);
                // x -= 1.0;
        temp_qf32_v = Q6_Vqf32_vsub_Vqf32Vsf(x_qf32_v, one_sf);
        x_v =  Q6_V_vmux_QVV(qlarger, Q6_Vsf_equals_Vqf32(temp_qf32_v), Q6_Vsf_equals_Vqf32(x_qf32_v));
        //    y = E4 + E5 * x;
        E_const = Q6_V_vsplat_R(e5);
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(E_const, x_v));
        E_const = Q6_V_vsplat_R(e4);
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

        //    y = E3 + y * x;
        E_const = Q6_V_vsplat_R(e3);
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(y_v, x_v));
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

        //    y = E2 + y * x;
        E_const = Q6_V_vsplat_R(e2);
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(y_v, x_v));
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

        //    y = E1 + y * x;
        E_const = Q6_V_vsplat_R(e1);
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(y_v, x_v));
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

        //    y = E0 + y * x;
        E_const = Q6_V_vsplat_R(e0);
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vmpy_VsfVsf(y_v, x_v));
        y_v = Q6_Vsf_equals_Vqf32(Q6_Vqf32_vadd_VsfVsf(y_v, E_const));

        //    y = 1.0 + y * x;
        y_v = Q6_Vqf32_vmpy_VsfVsf(y_v, x_v);
        E_const = Q6_V_vsplat_R(0x3f800000);
        y_v = Q6_Vqf32_vadd_Vqf32Vsf(y_v, E_const);

        //insert exponents
        //        y = ldexpf(y, k);
        //    y_v += k_v; // qf32
        // modify exponent
        y_v = Q6_Vsf_equals_Vqf32(y_v);

        // add k_v to the exponent of y_v
        HVX_Vector y_v_exponent = Q6_Vw_vasl_VwR(y_v, 1);

        y_v_exponent = Q6_Vuw_vlsr_VuwR(y_v_exponent, 24);

        y_v_exponent = Q6_Vw_vadd_VwVw(k_v, y_v_exponent);

        // exponent cannot be negative; if overflow is detected, result is set to zero
        HVX_VectorPred qy_v_negative_exponent = Q6_Q_vcmp_gt_VwVw(zero_v, y_v_exponent);

        y_v = Q6_Vw_vaslacc_VwVwR(y_v, k_v, 23);

        y_v = Q6_V_vmux_QVV(qy_v_negative_exponent, zero_v, y_v);

        vstu_variable(optr, leftover_size, y_v);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
