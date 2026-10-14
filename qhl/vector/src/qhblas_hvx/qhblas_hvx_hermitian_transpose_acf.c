/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_hermitian_transpose_acf.c

@brief
    HVX function that calculates the conjugate (Hermitian) transpose of a
    complex input matrix and stores the result in the complex output matrix.

    Function prototype
        int32_t qhblas_hvx_hermitian_transpose_acf(float complex *restrict input,
                                                      float complex *restrict output,
                                                      uint32_t m,
                                                      uint32_t n);

    Reference C code

        for (i = 0; i < m; i++)
            for (j = 0; j < n; j++)
                output[j*m+i] = conjf(input[i*n+j]);

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include "qhblas_hvx.h"
#include "hvx_internal.h"
#include <hexagon_types.h>
#include <hexagon_protos.h>

int32_t qhblas_hvx_hermitian_transpose_acf(
    float complex *restrict input,
    float complex *restrict output,
    uint32_t m,
    uint32_t n)
{
    if ((input == NULL) || (output == NULL) || (m == 0) || (n == 0))
    {
        return -1;
    }

    const int32_t stride = VLEN / (int32_t)sizeof(float complex); /* 16 complex per vector */

    // Interleaved [re, im, re, im, ...]: conjugation flips the sign bit of every odd word.
    HVX_Vector conj_mask;
    {
        qhl_hvx_vector_array m;
        for (int32_t w = 0; w < 32; w++)
        {
            m.uint32_array[w] = (w & 1) ? 0x80000000u : 0u;
        }
        conj_mask = m.vector;
    }

    float complex __attribute__((aligned(VLEN))) gather_buf[16];

    for (uint32_t j = 0; j < n; j++)
    {
        float complex *out_row = output + (size_t)j * m;

        uint32_t i = 0;
        for (; i + (uint32_t)stride <= m; i += (uint32_t)stride)
        {
            for (int32_t u = 0; u < stride; u++)
            {
                gather_buf[u] = input[(size_t)(i + (uint32_t)u) * n + j];
            }

            HVX_Vector conjugated = Q6_V_vxor_VV(*(HVX_Vector *)gather_buf, conj_mask);
            *(HVX_UVector *)(out_row + i) = conjugated;
        }

        if (i < m)
        {
            uint32_t tail_count = m - i;

            for (uint32_t u = 0; u < tail_count; u++)
            {
                gather_buf[u] = input[(size_t)(i + u) * n + j];
            }

            HVX_Vector conjugated = Q6_V_vxor_VV(*(HVX_Vector *)gather_buf, conj_mask);
            vstu_variable(out_row + i, tail_count * (uint32_t)sizeof(float complex), conjugated);
        }
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
