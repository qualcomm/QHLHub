/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_matrix_integrate_af.c

@brief
    HVX function that calculates matrix integrate of 32-bit float input matrixes
                              and stores the result in the output matrix.

    Function prototype
    int32_t qhblas_hvx_matrix_integrate_af(float *input, float *output, uint32_t m, uint32_t m);


=============================================================================**/

#if __HVX_ARCH__ >= 79

#include <stddef.h>
#include "hvx_internal.h"


#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

static int32_t qhblas_hvx_vector_integrate_af(float *input, float *output, uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr1 = (HVX_Vector *) input;
    HVX_Vector *optr = (HVX_Vector *) output;
    HVX_Vector sInput, sSum, sLeftSum, mask;
    HVX_Vector sD4Sum, sD8Sum, sD16Sum, sD32Sum, sD64Sum;
    HVX_Vector sline1p, sline1c, sline1;

    // HVX_Vector sout;

    int32_t block, l2fetch_block;
    int32_t leftover = size & 31;
    int32_t vectors_in_rounddown = size / 32;
    int32_t leftover_size = leftover * sizeof(float);

    HVX_Vector zero = Q6_V_vzero();
    HVX_Vector one = Q6_V_vsplat_R(0xffffffff);
    sLeftSum = Q6_V_vsplat_R(0x0);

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
            sInput = Q6_Vqf32_vadd_VsfVsf(sline1, zero);
            sSum =  Q6_Vqf32_vadd_Vqf32Vsf(sInput, sLeftSum);
            sD4Sum = Q6_V_vlalign_VVI(Q6_Vsf_equals_Vqf32(sSum),zero,4);
            sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD4Sum);
            sD8Sum = Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sSum),zero,8);
            sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD8Sum);
            sD16Sum = Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sSum),zero,16);
            sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD16Sum);
            sD32Sum = Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sSum),zero,32);
            sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD32Sum);
            sD64Sum = Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sSum),zero,64);
            sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD64Sum);
            sLeftSum = Q6_V_vlalign_VVR(zero,Q6_Vsf_equals_Vqf32(sSum),4);
            vmemu(optr++) = Q6_Vsf_equals_Vqf32(sSum);

            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr1, VLEN) && leftover == 0 ? sline1p : *iptr1++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);
            sInput = Q6_Vqf32_vadd_VsfVsf(sline1, zero);
            sSum =  Q6_Vqf32_vadd_Vqf32Vsf(sInput, sLeftSum);
            sD4Sum = Q6_V_vlalign_VVI(Q6_Vsf_equals_Vqf32(sSum),zero,4);
            sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD4Sum);
            sD8Sum = Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sSum),zero,8);
            sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD8Sum);
            sD16Sum = Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sSum),zero,16);
            sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD16Sum);
            sD32Sum = Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sSum),zero,32);
            sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD32Sum);
            sD64Sum = Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sSum),zero,64);
            sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD64Sum);
            sLeftSum = Q6_V_vlalign_VVR(zero,Q6_Vsf_equals_Vqf32(sSum),4);
        vmemu(optr++) = Q6_Vsf_equals_Vqf32(sSum);

        sline1p = sline1c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr1, leftover_size, VLEN)
                   ? sline1p
                   : *iptr1++);

        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        mask = Q6_V_valign_VVR(zero, one, (32-leftover)*4);
        sInput = Q6_Vqf32_vadd_VsfVsf(sline1, zero);
        sSum =  Q6_Vqf32_vadd_Vqf32Vsf(sInput, sLeftSum);
        sSum = Q6_V_vand_VV(Q6_Vsf_equals_Vqf32(sSum), mask);
        sD4Sum = Q6_V_vlalign_VVI(sSum,zero,4);
        sSum   = Q6_Vqf32_vadd_VsfVsf(sSum,sD4Sum);
        sD8Sum = Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sSum),zero,8);
        sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD8Sum);
        sD16Sum = Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sSum),zero,16);
        sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD16Sum);
        sD32Sum = Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sSum),zero,32);
        sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD32Sum);
        sD64Sum = Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sSum),zero,64);
        sSum   = Q6_Vqf32_vadd_Vqf32Vsf(sSum,sD64Sum);
        sSum = Q6_Vsf_equals_Vqf32(sSum);
        vstu_variable(optr, leftover_size, sSum);
    }

    return 0;
}



static int32_t qhblas_hvx_vector_add_af(float* input_1, float *input_2,
                                 float* output, size_t size)
{
    if ((input_1 == NULL) || (input_2 == NULL)
        || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector *iptr1 = (HVX_Vector *) input_1;
    HVX_Vector *iptr2 = (HVX_Vector *) input_2;
    HVX_Vector *optr = (HVX_Vector *) output;
    HVX_Vector sline1p, sline1c, sline1, sline2p, sline2c, sline2;
    HVX_Vector sout;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 31;
    int32_t vectors_in_rounddown = size / 32;
    int32_t leftover_size = leftover * sizeof(float);

    sline1p = *iptr1++;
    sline2p = *iptr2++;

    for (int32_t i = vectors_in_rounddown - 1; i > 0; i -= BLOCK_SIZE)
    {
        block = Q6_R_min_RR(i, BLOCK_SIZE);
        l2fetch_block = Q6_R_min_RR(i - L2FETCH_AHEAD, BLOCK_SIZE);

        if (l2fetch_block > 0)
        {
            l2fetch(iptr1 + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
            l2fetch(iptr2 + L2FETCH_AHEAD, VLEN, VLEN, l2fetch_block, 0);
        }

        for (int32_t j = 0; j < block; ++j)
        {
            sline1c = *iptr1++;
            sline2c = *iptr2++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
            sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);

            sout = Q6_Vqf32_vadd_VsfVsf(sline1, sline2);
            sout = Q6_Vsf_equals_Vqf32(sout);
            vmemu(optr++) = sout;

            sline1p = sline1c;
            sline2p = sline2c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr1, VLEN) && leftover == 0 ? sline1p : *iptr1++;
        sline2c = is_aligned(iptr2, VLEN) && leftover == 0 ? sline2p : *iptr2++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);

        sout = Q6_Vqf32_vadd_VsfVsf(sline1, sline2);
        sout = Q6_Vsf_equals_Vqf32(sout);
        vmemu(optr++) = sout;

        sline1p = sline1c;
        sline2p = sline2c;
    }

    // Handle leftover elements.
    if (leftover > 0)
    {
        sline1c = (is_in_one_chunk(iptr1, leftover_size, VLEN)
                   ? sline1p
                   : *iptr1++);
        sline2c = (is_in_one_chunk(iptr2, leftover_size, VLEN)
                   ? sline2p
                   : *iptr2++);
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input_1);
        sline2 = Q6_V_valign_VVR(sline2c, sline2p, (size_t) input_2);

        sout = Q6_Vqf32_vadd_VsfVsf(sline1, sline2);
        sout = Q6_Vsf_equals_Vqf32(sout);
        vstu_variable(optr, leftover_size, sout);
    }

    return 0;
}


int32_t qhblas_hvx_matrix_integrate_af(float* input, float* output, uint32_t m, uint32_t n)
{
    if ((input == NULL) || (output == NULL)
        || (m == 0) || (n == 0))
    {
        return -1;
    }

    qhblas_hvx_vector_integrate_af(input, output, n);
    for (uint32_t i = 1; i < m; i++) {
        qhblas_hvx_vector_integrate_af(input+i*n, output+i*n, n);
        qhblas_hvx_vector_add_af(output+i*n,output+(i-1)*n,output+i*n,n);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 79 */
