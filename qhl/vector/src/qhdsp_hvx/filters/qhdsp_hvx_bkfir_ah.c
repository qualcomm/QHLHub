/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_bkfir_ah.c

@brief
    Performs FIR filter with direct form.

    Function prototype
        int32_t qhdsp_hvx_bkfir_ah(
            int16_t *restrict input,
            int16_t *restrict coeffs,
            uint32_t taps,
            uint32_t length,
            int16_t *restrict output)

=============================================================================**/

#include <stddef.h>
#include "hvx_internal.h"


#ifndef VLEN
#define VLEN 128
#endif

#define ELEM_PER_VEC (VLEN/sizeof(int16_t))

// turn on this macro when no prefetching is needed
// #define SKIP_PREFETCH

// the number of blocks ahead(in units of VLEN), that start l2fetch
// this value should be adjusted according to the actual length of input and
// coefs
#define L2FETCH_AHEAD    (64)

int32_t qhdsp_hvx_bkfir_ah(
                           const int16_t *restrict input,
                           const int16_t *restrict coeffs,
                           uint32_t taps,
                           uint32_t length,
                           int16_t *restrict output)
{
    if ((input == NULL) || (coeffs == NULL) || (output == NULL) ||
        ((uint32_t) input & (VLEN-1)) || ((uint32_t) coeffs & (VLEN-1)) ||
        ((uint32_t) output & (VLEN-1)) || (taps & 63))
    {
        return -1;
    }

    uint32_t numOuterLoop = length / ELEM_PER_VEC;
    uint32_t numInnerLoop = taps / ELEM_PER_VEC;
    HVX_Vector *outputHvxPtr = (HVX_Vector *)output;
    HVX_Vector *inputHvxOuterPtr = (HVX_Vector *)input;

    for (uint32_t k = 0; k < numOuterLoop; k++)
    {
        HVX_VectorPair dsum0 = Q6_W_vzero();
        HVX_VectorPair dsum1 = Q6_W_vzero();
        HVX_Vector in;

        // vector load the input before the for loop, so that for its first
        // iteration, in = inNext gets the desired value.
        HVX_Vector *inputHvxInnerPtr = inputHvxOuterPtr;
        HVX_Vector inNext = *inputHvxInnerPtr++;
        int16_t *coefsPtr = (int16_t *)coeffs;
        for (uint32_t j = 0; j < numInnerLoop; j++, coefsPtr += ELEM_PER_VEC)
        {
           in = inNext;
           inNext = *inputHvxInnerPtr++;

           #ifndef SKIP_PREFETCH
           // Since the length of both input and coefs cannot be assumed, the l2prefetch is carried
           // out on a BLOCK_SIZE*1024 KiB level for these two inputs.
           // Prefetch every L2FETCH_AHEAD*VLEN bytes ahead of the calculation.
           if (j % L2FETCH_AHEAD == 0)
           {
                int32_t l2fetchBlock = Q6_R_min_RR(numInnerLoop - j - L2FETCH_AHEAD, L2FETCH_AHEAD);
                if (l2fetchBlock>0)
                {
                    l2fetch(&input[k * ELEM_PER_VEC + j * ELEM_PER_VEC + L2FETCH_AHEAD * VLEN], VLEN, VLEN, l2fetchBlock, 0);
                    l2fetch(&coeffs[j * ELEM_PER_VEC + L2FETCH_AHEAD*VLEN], VLEN, VLEN, l2fetchBlock, 0);
                }
           }
           #endif

           // each iteration does
           // coefsHvx0: c0,c0,c0,...,c0
           // coefsHvx1: c1,c1,c1,...,c1
           //
           // inNextAlign0: x0,x1,x2,...,x63
           // inNextAlign1: x1,x2,x3,...,x64
           //
           // after dot product
           // c0*x0,c0*x1,c0*x2,...,c0*x63
           // c1*x1,c1*x2,c1*x3,...,c1*x64
           //
           // then add vertically
           // y0 = c0*x0+c1*x1+...+c63*x63
           // y1 = c0*x1+c1*x2+...+c63*x64
           int16_t *coefsInnerPtr = coefsPtr;
           for (uint32_t i = 0; i < ELEM_PER_VEC; i += 2)
           {
               HVX_Vector coefsHvx0 = Q6_Vh_vsplat_R(*coefsInnerPtr++);
               HVX_Vector coefsHvx1 = Q6_Vh_vsplat_R(*coefsInnerPtr++);

               HVX_Vector inNextAlign0 = Q6_V_valign_VVR(inNext, in, i * sizeof(int16_t));
               HVX_Vector inNextAlign1 = Q6_V_valign_VVR(inNext, in, (i + 1) * sizeof(int16_t));

               HVX_VectorPair dmpy0 = Q6_Ww_vmpy_VhVh(inNextAlign0, coefsHvx0);
               dsum0 = Q6_Ww_vadd_WwWw_sat(dsum0, dmpy0);
               HVX_VectorPair dmpy1 = Q6_Ww_vmpy_VhVh(inNextAlign1, coefsHvx1);
               dsum1 = Q6_Ww_vadd_WwWw_sat(dsum1, dmpy1);
           }
        }

        HVX_VectorPair dsum = Q6_Ww_vadd_WwWw_sat(dsum0, dsum1);
        HVX_Vector sum = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum), Q6_V_lo_W(dsum), 15);

        *outputHvxPtr++ = sum;
        inputHvxOuterPtr++;
    }

    // Process separately the left samples if the length is not multiple of 64
    uint32_t numLeftOutput = length - numOuterLoop * ELEM_PER_VEC;
    if (numLeftOutput)
    {
        HVX_VectorPair dsum0 = Q6_W_vzero();
        HVX_VectorPair dsum1 = Q6_W_vzero();

        HVX_Vector in;
        HVX_Vector *inputHvxInnerPtr = inputHvxOuterPtr;
        HVX_Vector inNext = *inputHvxInnerPtr++;
        int16_t *coefsPtr = (int16_t *)coeffs;
        for (uint32_t j = 0; j < numInnerLoop; j++, coefsPtr += ELEM_PER_VEC)
        {
           in = inNext;
           inNext = *inputHvxInnerPtr++;

           int16_t *coefsInnerPtr = coefsPtr;
           for (uint32_t i = 0; i < ELEM_PER_VEC; i += 2)
           {
               HVX_Vector coefsHvx0 = Q6_Vh_vsplat_R(*coefsInnerPtr++);
               HVX_Vector coefsHvx1 = Q6_Vh_vsplat_R(*coefsInnerPtr++);

               HVX_Vector inNextAlign0 = Q6_V_valign_VVR(inNext, in, i * sizeof(int16_t));
               HVX_Vector inNextAlign1 = Q6_V_valign_VVR(inNext, in, (i + 1) * sizeof(int16_t));

               HVX_VectorPair dmpy0 = Q6_Ww_vmpy_VhVh(inNextAlign0, coefsHvx0);
               dsum0 = Q6_Ww_vadd_WwWw_sat(dsum0, dmpy0);
               HVX_VectorPair dmpy1 = Q6_Ww_vmpy_VhVh(inNextAlign1, coefsHvx1);
               dsum1 = Q6_Ww_vadd_WwWw_sat(dsum1, dmpy1);
           }
       }

       HVX_VectorPair dsum = Q6_Ww_vadd_WwWw_sat(dsum0, dsum1);
       HVX_Vector sum = Q6_Vh_vasr_VwVwR_sat(Q6_V_hi_W(dsum), Q6_V_lo_W(dsum), 15);

       HVX_VectorPred Qv = Q6_Q_vsetq_R(sizeof(int16_t) * numLeftOutput);
       Q6_vmem_QRIV(Qv, outputHvxPtr, sum);
    }

    return 0;
}

