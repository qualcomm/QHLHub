/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhmath_hvx_ceil_ahf.c

@brief
    HVX function that computes the largest integer value not greater than given
    argument for the elements of 16-bit float input array and stores the result
    in the 32-bit float output array.

    Function prototype
        int32_t qhmath_hvx_ceil_ahf(__fp16 *restrict input_matrix1,
                                    __fp16 *restrict output,
                                    uint32_t size);

    Reference C code

        float ceilf(float x)
        {
            union {float f; uint32_t i;} u = {x};
            int e = (int)(u.i >> 10 & 0x1f) - 0xf;
            uint32_t m;

            if (e >= 10)
                return x;
            if (e >= 0) {
                m = 0x000003ff >> e;
                if ((u.i & m) == 0)
                    return x;
                if (u.i >> 15 == 0)
                    u.i += m;
                u.i &= ~m;
            } else {
                if (u.i >> 15)
                    u.f = -0.0;
                else if (u.i << 1)
                    u.f = 1.0;
            }
            return u.f;
        }

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>
#include <stdio.h>
#include "hvx_internal.h"

#define BLOCK_SIZE (8 * 1024 / VLEN) // vector chunks
#define L2FETCH_AHEAD (BLOCK_SIZE)

#define FLOAT_MANTISA 10
#define FLOAT_EXPONENT_MASK 0x1f
#define FLOAT_EXPONENT_BIAS 0xf
#define FLOAT_MANTISA_MASK 0x000003ff
#define FLOAT_SIGN 15
#define FLOAT_NEG_0 0x8000
#define FLOAT_1 0x3c00

int32_t qhmath_hvx_ceil_ahf(__fp16 *restrict input,
                            __fp16 *restrict output,
                            uint32_t size)
{

    if (input == NULL || output == NULL || size == 0)
        return -1;

    HVX_Vector *iptr = (HVX_Vector *)input;
    HVX_UVector *optr = (HVX_UVector *)output;
    HVX_Vector sline1p, sline1c, sline1, sout1, sout2;
    HVX_Vector exp, man, manzero, sign, exppos_signneg, exppos_signpos, issignpos,
        shift1, iszero, negzero, zero, one;
    HVX_VectorPred expgte23, expgte0, maneqzero;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 63;
    int32_t vectors_in_rounddown = size / 64;
    int32_t leftover_size = leftover * sizeof(__fp16);

    HVX_Vector expmask = Q6_Vh_vsplat_R(FLOAT_EXPONENT_MASK);
    HVX_Vector expbias = Q6_Vh_vsplat_R(FLOAT_EXPONENT_BIAS);
    HVX_Vector manmask = Q6_Vh_vsplat_R(FLOAT_MANTISA_MASK);
    HVX_Vector exp23 = Q6_Vh_vsplat_R(23 - 1);
    HVX_Vector exp0 = Q6_Vh_vsplat_R(0 - 1);
    one = Q6_Vh_vsplat_R(FLOAT_1);
    negzero = Q6_Vh_vsplat_R(FLOAT_NEG_0);
    zero = Q6_V_vzero();

    sline1p = *iptr++;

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
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t)input);

            exp = Q6_Vh_vasr_VhR(sline1, FLOAT_MANTISA);
            exp = Q6_V_vand_VV(exp, expmask);
            exp = Q6_Vh_vsub_VhVh(exp, expbias);

            man = Q6_Vh_vasr_VhVh(manmask, exp);
            manzero = Q6_V_vand_VV(sline1, man);

            sign = Q6_Vh_vasr_VhR(sline1, FLOAT_SIGN);
            issignpos = Q6_Q_vcmp_eq_VhVh(sign, zero);

            expgte23 = Q6_Q_vcmp_gt_VhVh(exp, exp23);
            expgte0 = Q6_Q_vcmp_gt_VhVh(exp, exp0);
            maneqzero = Q6_Q_vcmp_eq_VhVh(manzero, zero);

            exppos_signpos = Q6_Vh_vadd_VhVh(sline1, man);
            man = Q6_V_vnot_V(man);
            exppos_signpos = Q6_V_vand_VV(exppos_signpos, man);
            exppos_signneg = Q6_V_vand_VV(sline1, man);
            shift1 = Q6_Vh_vasl_VhR(sline1, 1);
            iszero = Q6_Q_vcmp_eq_VhVh(shift1, zero);

            // exp >= 0
            sout1 = Q6_V_vmux_QVV(issignpos, exppos_signpos, exppos_signneg);
            sout1 = Q6_V_vmux_QVV(maneqzero, sline1, sout1);

            // exp < 0 (-1, 1)
            sout2 = Q6_V_vmux_QVV(iszero, sline1, one);
            sout2 = Q6_V_vmux_QVV(issignpos, sout2, negzero);

            sout1 = Q6_V_vmux_QVV(expgte0, sout1, sout2);
            sout1 = Q6_V_vmux_QVV(expgte23, sline1, sout1);

            *optr++ = sout1;

            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr, VLEN) && leftover == 0 ? sline1p : *iptr++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t)input);

        exp = Q6_Vh_vasr_VhR(sline1, FLOAT_MANTISA);
        exp = Q6_V_vand_VV(exp, expmask);
        exp = Q6_Vh_vsub_VhVh(exp, expbias);

        man = Q6_Vh_vasr_VhVh(manmask, exp);
        manzero = Q6_V_vand_VV(sline1, man);

        sign = Q6_Vh_vasr_VhR(sline1, FLOAT_SIGN);
        issignpos = Q6_Q_vcmp_eq_VhVh(sign, zero);

        expgte23 = Q6_Q_vcmp_gt_VhVh(exp, exp23);
        expgte0 = Q6_Q_vcmp_gt_VhVh(exp, exp0);
        maneqzero = Q6_Q_vcmp_eq_VhVh(manzero, zero);

        exppos_signpos = Q6_Vh_vadd_VhVh(sline1, man);
        man = Q6_V_vnot_V(man);
        exppos_signpos = Q6_V_vand_VV(exppos_signpos, man);
        exppos_signneg = Q6_V_vand_VV(sline1, man);
        shift1 = Q6_Vh_vasl_VhR(sline1, 1);
        iszero = Q6_Q_vcmp_eq_VhVh(shift1, zero);

        // exp >= 0
        sout1 = Q6_V_vmux_QVV(issignpos, exppos_signpos, exppos_signneg);
        sout1 = Q6_V_vmux_QVV(maneqzero, sline1, sout1);

        // exp < 0 (-1, 1)
        sout2 = Q6_V_vmux_QVV(iszero, sline1, one);
        sout2 = Q6_V_vmux_QVV(issignpos, sout2, negzero);

        sout1 = Q6_V_vmux_QVV(expgte0, sout1, sout2);
        sout1 = Q6_V_vmux_QVV(expgte23, sline1, sout1);

        *optr++ = sout1;

        sline1p = sline1c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr, leftover_size, VLEN)
                   ? sline1p
                   : *iptr++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t)input);

        exp = Q6_Vh_vasr_VhR(sline1, FLOAT_MANTISA);
        exp = Q6_V_vand_VV(exp, expmask);
        exp = Q6_Vh_vsub_VhVh(exp, expbias);

        man = Q6_Vh_vasr_VhVh(manmask, exp);
        manzero = Q6_V_vand_VV(sline1, man);

        sign = Q6_Vh_vasr_VhR(sline1, FLOAT_SIGN);
        issignpos = Q6_Q_vcmp_eq_VhVh(sign, zero);

        expgte23 = Q6_Q_vcmp_gt_VhVh(exp, exp23);
        expgte0 = Q6_Q_vcmp_gt_VhVh(exp, exp0);
        maneqzero = Q6_Q_vcmp_eq_VhVh(manzero, zero);

        exppos_signpos = Q6_Vh_vadd_VhVh(sline1, man);
        man = Q6_V_vnot_V(man);
        exppos_signpos = Q6_V_vand_VV(exppos_signpos, man);
        exppos_signneg = Q6_V_vand_VV(sline1, man);
        shift1 = Q6_Vh_vasl_VhR(sline1, 1);
        iszero = Q6_Q_vcmp_eq_VhVh(shift1, zero);

        // exp >= 0
        sout1 = Q6_V_vmux_QVV(issignpos, exppos_signpos, exppos_signneg);
        sout1 = Q6_V_vmux_QVV(maneqzero, sline1, sout1);

        // exp < 0 (-1, 1)
        sout2 = Q6_V_vmux_QVV(iszero, sline1, one);
        sout2 = Q6_V_vmux_QVV(issignpos, sout2, negzero);

        sout1 = Q6_V_vmux_QVV(expgte0, sout1, sout2);
        sout1 = Q6_V_vmux_QVV(expgte23, sline1, sout1);

        vstu_variable(optr, leftover_size, sout1);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
