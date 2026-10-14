/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhcomplex_hvx_conj_acf.c

@brief
    HVX function that computes the complex conjugate over the elements of an
    input array of float complex values.

    Function prototype
        int32_t qhcomplex_hvx_conj_acf(float complex *restrict input,
                                        float complex *restrict output,
                                        uint32_t size)

    Reference C code

       (a + bi)* = a - bi

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>

#include "qhcomplex_hvx.h"
#include <hexagon_types.h>
#include <hexagon_protos.h>

#define VLEN 128

int32_t qhcomplex_hvx_conj_acf(float complex *restrict input, float complex *restrict output, uint32_t size)
{
    if ((input == NULL) || (output == NULL) || (size == 0))
    {
        return -1;
    }

    int stride = VLEN / (int)sizeof(float complex);  /* 16 complex per vector */
    int vec_iters = (int)size / stride;
    int tail_elems = (int)size % stride;

    const HVX_Vector *src = (const HVX_Vector *)input;
          HVX_Vector *dst = (HVX_Vector *)output;

    /* Negation mask: flip sign bit of float (bit 31). */
    HVX_Vector neg_mask = Q6_V_vsplat_R(0x80000000);

    /* Main vectorized loop - process 16 complex numbers per iteration. */
    for (int i = 0; i < vec_iters; i++)
    {
        HVX_Vector v = *src++;

        /* Deinterleave real and imaginary parts using vdeal. */
        HVX_VectorPair deinterleaved = Q6_W_vdeal_VVR(v, v, -4);
        HVX_Vector real = Q6_V_lo_W(deinterleaved);
        HVX_Vector imag = Q6_V_hi_W(deinterleaved);

        imag = Q6_V_vxor_VV(imag, neg_mask);

        /* Interleave real and imaginary parts back using vshuff. */
        HVX_VectorPair interleaved = Q6_W_vshuff_VVR(imag, real, -4);
        HVX_Vector result = Q6_V_lo_W(interleaved);

        *dst++ = result;
    }

    /* Tail: remaining elements, handled with a predicated store. */
    if (tail_elems > 0)
    {
        int tail_bytes = tail_elems * (int)sizeof(float complex);
        HVX_VectorPred pred = Q6_Q_vsetq2_R(tail_bytes);

        HVX_Vector tail_v = *src;

        HVX_VectorPair deinterleaved = Q6_W_vdeal_VVR(tail_v, tail_v, -4);
        HVX_Vector real = Q6_V_lo_W(deinterleaved);
        HVX_Vector imag = Q6_V_hi_W(deinterleaved);

        imag = Q6_V_vxor_VV(imag, neg_mask);

        HVX_VectorPair interleaved = Q6_W_vshuff_VVR(imag, real, -4);
        HVX_Vector tail_r = Q6_V_lo_W(interleaved);

        Q6_vmem_QRIV(pred, dst, tail_r);
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
