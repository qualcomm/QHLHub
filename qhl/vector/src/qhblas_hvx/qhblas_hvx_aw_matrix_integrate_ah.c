/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_aw_matrix_integrate_ah.c

@brief
    HVX function that calculates matrix integrate of 16-bit input matrixes
                              and stores the result in the output matrix of 32-bit values.

    Function prototype
    int32_t qhblas_hvx_aw_matrix_integrate_ah(int16_t* input, int32_t* output, uint32_t m, uint32_t n);


=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"


#define BLOCK_SIZE       (8*1024/VLEN)  // vector chunks
#define L2FETCH_AHEAD    (BLOCK_SIZE)

static int32_t qhblas_hvx_aw_vector_integrate_ah(int16_t *input,
                                                 int32_t *output,
                                                 uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    HVX_Vector  sSum, sLeftSum, mask;
    HVX_Vector  sD4Sum, sD8Sum, sD16Sum, sD32Sum, sD64Sum;
    HVX_Vector sPIntgOdd, sPIntgEven, sEvenPixels, sD1PItgOdd;
    HVX_Vector *iptr1 = (HVX_Vector *) input;
    HVX_Vector *optr = (HVX_Vector *) output;

    HVX_Vector one = Q6_V_vsplat_R(0xffffffff);
    HVX_Vector zero = Q6_V_vzero();
    int const1 = 0x01010101;
    sLeftSum = Q6_V_vzero();

    HVX_Vector sline1p, sline1c, sline1;
    HVX_VectorPair  dDealExtend, dResult;
    int32_t block, l2fetch_block;
    int32_t leftover = size & 63;
    int32_t vectors_in_rounddown = size / 64;
    int32_t leftover_size = leftover * sizeof(int16_t);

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

            sSum = Q6_Vw_vdmpy_VhRb(sline1,const1);
            // Add the previous into the sum
            sSum =  Q6_Vw_vadd_VwVw(sSum, sLeftSum);
            sD4Sum = Q6_V_vlalign_VVI(sSum,zero,4);
            sSum   = Q6_Vw_vadd_VwVw(sSum,sD4Sum);
            sD8Sum = Q6_V_vlalign_VVR(sSum,zero,8);
            sSum   = Q6_Vw_vadd_VwVw(sSum,sD8Sum);
            sD16Sum = Q6_V_vlalign_VVR(sSum,zero,16);
            sSum   = Q6_Vw_vadd_VwVw(sSum,sD16Sum);
            sD32Sum = Q6_V_vlalign_VVR(sSum,zero,32);
            sSum   = Q6_Vw_vadd_VwVw(sSum,sD32Sum);
            sD64Sum = Q6_V_vlalign_VVR(sSum,zero,64);
            sPIntgOdd = Q6_Vw_vadd_VwVw(sSum,sD64Sum);
            // finish the adding of the last line

            dDealExtend = Q6_Ww_vsxt_Vh(sline1);

            sEvenPixels = Q6_Vw_vadd_VwVw(Q6_V_lo_W(dDealExtend), sLeftSum);
            sD1PItgOdd = Q6_V_vlalign_VVI(sPIntgOdd,zero,4);

            sPIntgEven = Q6_Vw_vadd_VwVw(sD1PItgOdd,sEvenPixels);


            dResult = Q6_W_vshuff_VVR(sPIntgOdd, sPIntgEven,-4);

            sLeftSum = Q6_V_vlalign_VVR(zero,Q6_V_hi_W(dResult),4);
            vmemu(optr++) = Q6_V_lo_W(dResult);
            vmemu(optr++) = Q6_V_hi_W(dResult);

            sline1p = sline1c;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (vectors_in_rounddown > 0)
    {
        sline1c = is_aligned(iptr1, VLEN) && leftover == 0 ? sline1p : *iptr1++;
        sline1 = Q6_V_valign_VVR(sline1c, sline1p, (size_t) input);

        sSum = Q6_Vw_vdmpy_VhRb(sline1,const1);
        // Add the previous into the sum
        sSum =  Q6_Vw_vadd_VwVw(sSum, sLeftSum);
        sD4Sum = Q6_V_vlalign_VVI(sSum,zero,4);
        sSum   = Q6_Vw_vadd_VwVw(sSum,sD4Sum);
        sD8Sum = Q6_V_vlalign_VVR(sSum,zero,8);
        sSum   = Q6_Vw_vadd_VwVw(sSum,sD8Sum);
        sD16Sum = Q6_V_vlalign_VVR(sSum,zero,16);
        sSum   = Q6_Vw_vadd_VwVw(sSum,sD16Sum);
        sD32Sum = Q6_V_vlalign_VVR(sSum,zero,32);
        sSum   = Q6_Vw_vadd_VwVw(sSum,sD32Sum);
        sD64Sum = Q6_V_vlalign_VVR(sSum,zero,64);
        sPIntgOdd = Q6_Vw_vadd_VwVw(sSum,sD64Sum);
        // finish the adding of the last line

        dDealExtend = Q6_Ww_vsxt_Vh(sline1);

        sEvenPixels = Q6_Vw_vadd_VwVw(Q6_V_lo_W(dDealExtend), sLeftSum);
        sD1PItgOdd = Q6_V_vlalign_VVI(sPIntgOdd,zero,4);

        sPIntgEven = Q6_Vw_vadd_VwVw(sD1PItgOdd,sEvenPixels);


        dResult = Q6_W_vshuff_VVR(sPIntgOdd, sPIntgEven,-4);

        sLeftSum = Q6_V_vlalign_VVR(zero,Q6_V_hi_W(dResult),4);
        vmemu(optr++) = Q6_V_lo_W(dResult);
        vmemu(optr++) = Q6_V_hi_W(dResult);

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
        sline1 = Q6_V_vand_VV(sline1, mask);
        sSum = Q6_Vw_vdmpy_VhRb(sline1,const1);
        // Add the previous into the sum
        sSum =  Q6_Vw_vadd_VwVw(sSum, sLeftSum);
        sD4Sum = Q6_V_vlalign_VVI(sSum,zero,4);
        sSum   = Q6_Vw_vadd_VwVw(sSum,sD4Sum);
        sD8Sum = Q6_V_vlalign_VVR(sSum,zero,8);
        sSum   = Q6_Vw_vadd_VwVw(sSum,sD8Sum);
        sD16Sum = Q6_V_vlalign_VVR(sSum,zero,16);
        sSum   = Q6_Vw_vadd_VwVw(sSum,sD16Sum);
        sD32Sum = Q6_V_vlalign_VVR(sSum,zero,32);
        sSum   = Q6_Vw_vadd_VwVw(sSum,sD32Sum);
        sD64Sum = Q6_V_vlalign_VVR(sSum,zero,64);
        sPIntgOdd = Q6_Vw_vadd_VwVw(sSum,sD64Sum);
        // finish the adding of the last line

        dDealExtend = Q6_Ww_vsxt_Vh(sline1);

        sEvenPixels = Q6_Vw_vadd_VwVw(Q6_V_lo_W(dDealExtend), sLeftSum);
        sD1PItgOdd = Q6_V_vlalign_VVI(sPIntgOdd,zero,4);

        sPIntgEven = Q6_Vw_vadd_VwVw(sD1PItgOdd,sEvenPixels);


        dResult = Q6_W_vshuff_VVR(sPIntgOdd, sPIntgEven,-4);

        if (leftover > 32)
        {
            vmemu(optr++) = Q6_V_lo_W(dResult);
            vstu_variable(optr, (leftover-32)*4, Q6_V_hi_W(dResult));
        }
        else
        {
            vstu_variable(optr, leftover_size*2, Q6_V_lo_W(dResult));
        }

    }

    return 0;
}


static int32_t qhblas_hvx_vector_add_aw(
    int32_t *restrict input_1,
    int32_t *restrict input_2,
    int32_t *restrict output,
    uint32_t size)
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
    int32_t leftover_size = leftover * sizeof(int32_t);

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

            sout = Q6_Vw_vadd_VwVw(sline1, sline2);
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

        sout = Q6_Vw_vadd_VwVw(sline1, sline2);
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

        sout = Q6_Vw_vadd_VwVw(sline1, sline2);
        vstu_variable(optr, leftover_size, sout);
    }

    return 0;
}


int32_t qhblas_hvx_aw_matrix_integrate_ah(int16_t* input, int32_t* output, uint32_t m, uint32_t n)
{
    if ((input == NULL) || (output == NULL)
        || (m == 0) || (n == 0))
    {
        return -1;
    }

    qhblas_hvx_aw_vector_integrate_ah(input, output, n);
    for (uint32_t i = 1; i < m; i++) {
        qhblas_hvx_aw_vector_integrate_ah(input+i*n, output+i*n, n);
        qhblas_hvx_vector_add_aw(output+i*n,output+(i-1)*n,output+i*n,n);
    }

    return 0;
}
