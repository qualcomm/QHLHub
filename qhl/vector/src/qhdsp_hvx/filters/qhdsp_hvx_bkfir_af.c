/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_bkfir_af.c

@brief
    Performs FIR filter with direct form.

    Function prototype
        int32_t qhdsp_hvx_bkfir_af(const float *restrict input,
                                  const float *restrict coefs,
                                  uint32_t taps,
                                  uint32_t length,
                                  float *restrict output)

=============================================================================**/
#if __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79

#include "hvx_internal.h"
#include <stdio.h>

#ifndef VLEN
#define VLEN 128
#endif

#define QFLOATS_PER_VEC (VLEN/sizeof(float))

// turn on this macro when no prefetching is needed
// #define SKIP_PREFETCH

// the number of blocks ahead(in units of VLEN), that start l2fetch
// this value should be adjusted according to the actual length of input and
// coefs
#define L2FETCH_AHEAD    (64)

int32_t qhdsp_hvx_bkfir_af(const float *restrict input,
                          const float *restrict coefs,
                          uint32_t taps,
                          uint32_t length,
                          float *restrict output)
{
    if ((input == NULL) || (coefs == NULL) || (output == NULL) ||
        ((uint32_t) input & (VLEN-1)) || ((uint32_t) coefs & (VLEN-1)) ||
        ((uint32_t) output & (VLEN-1)))
    {
        return -1;
    }

    uint32_t numOuterLoop = length / QFLOATS_PER_VEC;
    uint32_t numInnerLoop = taps / QFLOATS_PER_VEC;
    HVX_Vector *outputHvxPtr = (HVX_Vector *)output;
    HVX_Vector *inputHvxOuterPtr = (HVX_Vector *)input;

    uint32_t *coefsPtr;
    int j;
    int leftover_coefs = taps - numInnerLoop * QFLOATS_PER_VEC;
    for (uint32_t k = 0; k < numOuterLoop; k++)
    {
        HVX_Vector sum = Q6_V_vzero();
        HVX_Vector in;
        // vector load the input before the for loop, so that for its first
        // iteration, in = inNext gets the desired value.
        HVX_Vector *inputHvxInnerPtr = inputHvxOuterPtr;
        HVX_Vector inNext = *inputHvxInnerPtr++;
        for (j = 0, coefsPtr = (uint32_t *)coefs; j < numInnerLoop; j++, coefsPtr += QFLOATS_PER_VEC)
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
                    l2fetch(&input[k * QFLOATS_PER_VEC + j * QFLOATS_PER_VEC + L2FETCH_AHEAD * VLEN], VLEN, VLEN, l2fetchBlock, 0);
                    l2fetch(&coefs[j * QFLOATS_PER_VEC + L2FETCH_AHEAD*VLEN], VLEN, VLEN, l2fetchBlock, 0);
                }
           }
           #endif

           // each iteration does
           // coefsHvx0: c0,c0,c0,...,c0
           // coefsHvx1: c1,c1,c1,...,c1
           //
           // inNextAlign0: x0,x1,x2,...,x31
           // inNextAlign1: x1,x2,x3,...,x32
           //
           // after dot product
           // c0*x0,c0*x1,c0*x2,...,c0*x31
           // c1*x1,c1*x2,c1*x3,...,c1*x32
           //
           // then add vertically
           // y0 = c0*x0+c1*x1+...+c31*x31
           // y1 = c0*x1+c1*x2+...+c31*x32
           for (uint32_t i = 0, *coefsInnerPtr = coefsPtr; i < QFLOATS_PER_VEC; i += 2)
           {
               HVX_Vector coefsHvx0 = Q6_V_vsplat_R(*coefsInnerPtr++);
               HVX_Vector coefsHvx1 = Q6_V_vsplat_R(*coefsInnerPtr++);

               HVX_Vector inNextAlign0 = Q6_V_valign_VVR(inNext, in, i * 4);
               HVX_Vector inNextAlign1 = Q6_V_valign_VVR(inNext, in, (i + 1) * 4);

               HVX_Vector product0 = Q6_Vqf32_vmpy_VsfVsf(inNextAlign0, coefsHvx0);
               HVX_Vector product1 = Q6_Vqf32_vmpy_VsfVsf(inNextAlign1, coefsHvx1);

               sum = Q6_Vqf32_vadd_Vqf32Vqf32(product0, sum);
               sum = Q6_Vqf32_vadd_Vqf32Vqf32(product1, sum);
           }
        }

        if(leftover_coefs > 0)
        {
           in = inNext;
           inNext = *inputHvxInnerPtr++;

           for (uint32_t i = 0, *coefsInnerPtr = coefsPtr; i < leftover_coefs; i += 2)
           {
               HVX_Vector coefsHvx0 = Q6_V_vsplat_R(*coefsInnerPtr++);
               HVX_Vector coefsHvx1 = Q6_V_vsplat_R(*coefsInnerPtr++);

               HVX_Vector inNextAlign0 = Q6_V_valign_VVR(inNext, in, i * 4);
               HVX_Vector inNextAlign1 = Q6_V_valign_VVR(inNext, in, (i + 1) * 4);

               HVX_Vector product0 = Q6_Vqf32_vmpy_VsfVsf(inNextAlign0, coefsHvx0);
               HVX_Vector product1 = Q6_Vqf32_vmpy_VsfVsf(inNextAlign1, coefsHvx1);

               sum = Q6_Vqf32_vadd_Vqf32Vqf32(product0, sum);
               sum = Q6_Vqf32_vadd_Vqf32Vqf32(product1, sum);
           }
        }

        // convert from qf32 to sf
        sum = Q6_Vsf_equals_Vqf32(sum);

        *outputHvxPtr++ = sum;
        inputHvxOuterPtr++;
    }

    // Process separately the left samples if the length is not multiple of 32
    uint32_t numLeftOutput = length - numOuterLoop * QFLOATS_PER_VEC;
    if (numLeftOutput)
    {
        HVX_Vector sum = Q6_V_vzero();

        HVX_Vector in;
        HVX_Vector *inputHvxInnerPtr = inputHvxOuterPtr;
        HVX_Vector inNext = *inputHvxInnerPtr++;
        for (j = 0, coefsPtr = (uint32_t *)coefs; j < numInnerLoop; j++, coefsPtr += QFLOATS_PER_VEC)
        {
           in = inNext;
           inNext = *inputHvxInnerPtr++;

           for (uint32_t i = 0, *coefsInnerPtr = coefsPtr; i < QFLOATS_PER_VEC; i += 2)
           {
               HVX_Vector coefsHvx0 = Q6_V_vsplat_R(*coefsInnerPtr++);
               HVX_Vector coefsHvx1 = Q6_V_vsplat_R(*coefsInnerPtr++);

               HVX_Vector inNextAlign0 = Q6_V_valign_VVR(inNext, in, i * 4);
               HVX_Vector inNextAlign1 = Q6_V_valign_VVR(inNext, in, (i + 1) * 4);

               HVX_Vector product0 = Q6_Vqf32_vmpy_VsfVsf(inNextAlign0, coefsHvx0);
               HVX_Vector product1 = Q6_Vqf32_vmpy_VsfVsf(inNextAlign1, coefsHvx1);

               sum = Q6_Vqf32_vadd_Vqf32Vqf32(product0, sum);
               sum = Q6_Vqf32_vadd_Vqf32Vqf32(product1, sum);
           }
        }

        if(leftover_coefs > 0)
        {
           in = inNext;
           inNext = *inputHvxInnerPtr++;

           for (uint32_t i = 0, *coefsInnerPtr = coefsPtr; i < leftover_coefs; i += 2)
           {
                   HVX_Vector coefsHvx0 = Q6_V_vsplat_R(*coefsInnerPtr++);
                   HVX_Vector coefsHvx1 = Q6_V_vsplat_R(*coefsInnerPtr++);

                   HVX_Vector inNextAlign0 = Q6_V_valign_VVR(inNext, in, i * 4);
                   HVX_Vector inNextAlign1 = Q6_V_valign_VVR(inNext, in, (i + 1) * 4);

                   HVX_Vector product0 = Q6_Vqf32_vmpy_VsfVsf(inNextAlign0, coefsHvx0);
                   HVX_Vector product1 = Q6_Vqf32_vmpy_VsfVsf(inNextAlign1, coefsHvx1);

                   sum = Q6_Vqf32_vadd_Vqf32Vqf32(product0, sum);
                   sum = Q6_Vqf32_vadd_Vqf32Vqf32(product1, sum);
           }
        }

       sum = Q6_Vsf_equals_Vqf32(sum);

       HVX_VectorPred Qv = Q6_Q_vsetq_R(4 * numLeftOutput);
       Q6_vmem_QRIV(Qv, outputHvxPtr, sum);
    }

    return 0;
}
#endif /* __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79 */

