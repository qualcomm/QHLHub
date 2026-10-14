/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_vector_integrate_ahf.c

@brief
    HVX function that calculates vector integrate of 16-bit float input vector
    and stores the result in the 16-bit float output vector.

    Function prototype
        int32_t qhblas_hvx_vector_integrate_ahf(__fp16 *input,
                                                __fp16 *output,
                                                uint32_t size);

=============================================================================**/

#if __HVX_ARCH__ >= 79

#include <stddef.h>
#include "hvx_internal.h"

#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

int32_t qhblas_hvx_vector_integrate_ahf(__fp16 *input,
                                        __fp16 *output,
                                        uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector sInput, sSum, sLeftSum, mask;
    HVX_Vector sD2Sum, sD4Sum, sD8Sum, sD16Sum, sD32Sum, sD64Sum;
    HVX_Vector *iptr1 = (HVX_Vector *) input;
    HVX_Vector *optr = (HVX_Vector *) output;
    HVX_Vector sline1p, sline1c, sline1;
    HVX_Vector one = Q6_V_vsplat_R(0xffffffff);
    HVX_Vector zero = Q6_V_vzero();
    sLeftSum = Q6_V_vzero();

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

            sInput = Q6_Vqf16_vadd_VhfVhf(sline1, zero);
            sSum =  Q6_Vqf16_vadd_Vqf16Vhf(sInput, sLeftSum);
            sD2Sum = Q6_V_vlalign_VVI(Q6_Vhf_equals_Vqf16(sSum),zero,2);
            sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD2Sum);
            sD4Sum = Q6_V_vlalign_VVI(Q6_Vhf_equals_Vqf16(sSum),zero,4);
            sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD4Sum);
            sD8Sum = Q6_V_vlalign_VVR(Q6_Vhf_equals_Vqf16(sSum),zero,8);
            sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD8Sum);
            sD16Sum = Q6_V_vlalign_VVR(Q6_Vhf_equals_Vqf16(sSum),zero,16);
            sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD16Sum);
            sD32Sum = Q6_V_vlalign_VVR(Q6_Vhf_equals_Vqf16(sSum),zero,32);
            sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD32Sum);
            sD64Sum = Q6_V_vlalign_VVR(Q6_Vhf_equals_Vqf16(sSum),zero,64);
            sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD64Sum);
            sLeftSum = Q6_V_vlalign_VVR(zero,Q6_Vhf_equals_Vqf16(sSum),2);
            vmemu(optr++) = Q6_Vhf_equals_Vqf16(sSum);
            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr1, VLEN) && leftover == 0 ? sline1p : *iptr1++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        sInput = Q6_Vqf16_vadd_VhfVhf(sline1, zero);
        sSum =  Q6_Vqf16_vadd_Vqf16Vhf(sInput, sLeftSum);
        sD2Sum = Q6_V_vlalign_VVI(Q6_Vhf_equals_Vqf16(sSum),zero,2);
        sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD2Sum);
        sD4Sum = Q6_V_vlalign_VVI(Q6_Vhf_equals_Vqf16(sSum),zero,4);
        sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD4Sum);
        sD8Sum = Q6_V_vlalign_VVR(Q6_Vhf_equals_Vqf16(sSum),zero,8);
        sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD8Sum);
        sD16Sum = Q6_V_vlalign_VVR(Q6_Vhf_equals_Vqf16(sSum),zero,16);
        sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD16Sum);
        sD32Sum = Q6_V_vlalign_VVR(Q6_Vhf_equals_Vqf16(sSum),zero,32);
        sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD32Sum);
        sD64Sum = Q6_V_vlalign_VVR(Q6_Vhf_equals_Vqf16(sSum),zero,64);
        sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD64Sum);
        sLeftSum = Q6_V_vlalign_VVR(zero,Q6_Vhf_equals_Vqf16(sSum),2);
        vmemu(optr++) = Q6_Vhf_equals_Vqf16(sSum);

        sline1p = sline1c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr1, leftover_size, VLEN)
                   ? sline1p
                   : *iptr1++);

        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        mask = Q6_V_valign_VVR(zero, one, (64-leftover)*2);
        sInput = Q6_Vqf16_vadd_VhfVhf(sline1, zero);
        sSum =  Q6_Vqf16_vadd_Vqf16Vhf(sInput, sLeftSum);
        sSum = Q6_V_vand_VV(Q6_Vhf_equals_Vqf16(sSum), mask);
        sD2Sum = Q6_V_vlalign_VVI(sSum,zero,2);
        sSum   = Q6_Vqf16_vadd_VhfVhf(sSum,sD2Sum);
        sD4Sum = Q6_V_vlalign_VVI(Q6_Vhf_equals_Vqf16(sSum),zero,4);
        sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD4Sum);
        sD8Sum = Q6_V_vlalign_VVR(Q6_Vhf_equals_Vqf16(sSum),zero,8);
        sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD8Sum);
        sD16Sum = Q6_V_vlalign_VVR(Q6_Vhf_equals_Vqf16(sSum),zero,16);
        sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD16Sum);
        sD32Sum = Q6_V_vlalign_VVR(Q6_Vhf_equals_Vqf16(sSum),zero,32);
        sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD32Sum);
        sD64Sum = Q6_V_vlalign_VVR(Q6_Vhf_equals_Vqf16(sSum),zero,64);
        sSum   = Q6_Vqf16_vadd_Vqf16Vhf(sSum,sD64Sum);
        sSum = Q6_Vhf_equals_Vqf16(sSum);
        vstu_variable(optr, leftover_size, sSum);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 79 */
