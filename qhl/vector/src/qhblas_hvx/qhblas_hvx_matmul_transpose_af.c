/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_matmul_transpose_af.c

@brief
    HVX function that calculates product of a 32-bit float input matrix and
    the transpose of a second 32-bit float input matrix (C = A * B^T) and
    stores the result in the 32-bit float output matrix.

    Function prototype
        int32_t qhblas_hvx_matmul_transpose_af(float *input_matrix1,
                                               float *input_matrix2,
                                               float *output,
                                               uint32_t m,
                                               uint32_t n,
                                               uint32_t p);

    Reference C code

        for (i = 0; i < m; i++)
            for (j = 0; j < p; j++)
            {
                output[i*p+j] = 0;
                for (k = 0; k < n; k++)
                    output[i*p+j] += input_matrix1[i*n+k] * input_matrix2[j*n+k];
            }

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>
#include "hvx_internal.h"

static inline float hvx_row_dot_product_af(const float *restrict a_row,
                                            const float *restrict b_row,
                                            uint32_t n,
                                            HVX_Vector zero_v,
                                            HVX_Vector zero_qf)
{
    int32_t stride = VLEN / (int32_t)sizeof(float);
    uint32_t k = 0;
    HVX_Vector acc = zero_qf;

    for (; k + (uint32_t)stride <= n; k += (uint32_t)stride)
    {
        HVX_Vector va = Q6_Vqf32_vadd_VsfVsf(*(const HVX_UVector *)(a_row + k), zero_v);
        HVX_Vector vb = Q6_Vqf32_vadd_VsfVsf(*(const HVX_UVector *)(b_row + k), zero_v);
        acc = Q6_Vqf32_vadd_Vqf32Vqf32(acc, Q6_Vqf32_vmpy_Vqf32Vqf32(va, vb));
    }

    if (k < n)
    {
        int32_t tail_bytes = (int32_t)(n - k) * (int32_t)sizeof(float);
        HVX_VectorPred pred = Q6_Q_vsetq_R(tail_bytes);

        HVX_Vector va = Q6_Vqf32_vadd_VsfVsf(*(const HVX_UVector *)(a_row + k), zero_v);
        HVX_Vector vb_sf = Q6_V_vmux_QVV(pred, *(const HVX_UVector *)(b_row + k), zero_v);
        HVX_Vector vb = Q6_Vqf32_vadd_VsfVsf(vb_sf, zero_v);
        acc = Q6_Vqf32_vadd_Vqf32Vqf32(acc, Q6_Vqf32_vmpy_Vqf32Vqf32(va, vb));
    }

    for (int32_t dist = 64; dist >= 4; dist >>= 1)
    {
        HVX_Vector temp = Q6_V_vror_VR(Q6_Vsf_equals_Vqf32(acc), dist);
        acc = Q6_Vqf32_vadd_Vqf32Vsf(acc, temp);
    }

    HVX_Vector res_sf = Q6_Vsf_equals_Vqf32(acc);
    union { uint32_t u; float f; } out;
    out.u = Q6_R_vextract_VR(res_sf, 0);
    return out.f;
}

int32_t qhblas_hvx_matmul_transpose_af(
    float *restrict input_matrix1,
    float *restrict input_matrix2,
    float *restrict output,
    uint32_t m,
    uint32_t n,
    uint32_t p)
{
    if (input_matrix1 == NULL || input_matrix2 == NULL || output == NULL
        || m == 0 || n == 0 || p == 0)
    {
        return -1;
    }

    HVX_Vector zero_v  = Q6_V_vzero();
    HVX_Vector zero_qf = Q6_Vqf32_vadd_VsfVsf(zero_v, zero_v);

    for (uint32_t i = 0; i < m; i++)
    {
        const float *a_row = input_matrix1 + i * n;
        float *c_row = output + i * p;

        for (uint32_t j = 0; j < p; j++)
        {
            const float *b_row = input_matrix2 + j * n;
            c_row[j] = hvx_row_dot_product_af(a_row, b_row, n, zero_v, zero_qf);
        }
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
