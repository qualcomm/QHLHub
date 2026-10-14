/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_matrix_sym_rank_k_update_af.c

@brief
    HVX function that calculates symmetric rank-k update of 32 bit float input
    matrix (GEMM) and stores the result in the 32-bit float output matrix.

    Function prototype
        int32_t qhblas_hvx_matrix_sym_rank_k_update_af(float *input_matrix1,
                                                float *input_matrix2,
                                                float *output,
                                                uint32_t n,
                                                uint32_t m);

=============================================================================**/

#if __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79

#include <stddef.h>

#include "hvx_internal.h"

static int32_t
hvx_gemm_vf_fast(float *restrict input_matrix1,
                 float *restrict input_matrix2,
                 float *restrict output,
                 uint32_t n,
                 uint32_t m)
{
    HVX_Vector *iptr1, *iptr2;
    HVX_Vector sline1, sline2, temp;
    qhl_hvx_vector_array sout;
    int32_t vectors_in_rounddown = m / 32;
    HVX_Vector zero;
    zero = Q6_V_vzero();

    for (int32_t ncnt = 0; ncnt < n; ++ncnt)
    {
        if (ncnt + 1 < n)
        {
            for (uint32_t i = 0; i < n; i += 16)
            {
                float *addr = input_matrix1 + (ncnt + 1) * n + i;
                Q6_dcfetch_A(addr);
            }
        }

        for (uint32_t mcnt = ncnt; mcnt < n; mcnt++)
        {
            iptr1 = (HVX_Vector*)(input_matrix2 + mcnt * m);
            iptr2 = (HVX_Vector*)(input_matrix2 + ncnt * m);
            sout.vector = Q6_V_vzero();

            for (int32_t j = 0; j < vectors_in_rounddown; ++j)
            {
                sline1 = *iptr1++;
                sline2 = *iptr2++;;

                temp = Q6_Vqf32_vmpy_VsfVsf(sline1, sline2);
                sout.vector = Q6_Vqf32_vadd_Vqf32Vqf32(sout.vector, temp);
            }
            for (int32_t i = 64; i >= 4; i >>= 1)
            {
                sout.vector = Q6_Vqf32_vadd_Vqf32Vqf32(sout.vector,
                                                Q6_V_vlalign_VVR(sout.vector, zero, i));
            }
            sout.vector = Q6_Vsf_equals_Vqf32(sout.vector);

            output[ncnt*n+mcnt] = input_matrix1[ncnt*n+mcnt] - sout.float32_array[31];
            output[mcnt*n+ncnt] = input_matrix1[ncnt*n+mcnt] - sout.float32_array[31];
        }
    }

    return 0;
}

int32_t
qhblas_hvx_matrix_sym_rank_k_update_af(float *restrict input_matrix1,
                                float *restrict input_matrix2,
                                float *restrict output,
                                uint32_t n,
                                uint32_t m)
{
    if (input_matrix1 == NULL || input_matrix2 == NULL || output == NULL || n == 0)
    {
        return -1;
    }

    if (((uint32_t)input_matrix2 & (VLEN-1)) == 0 && (m & 31) == 0)
    {
        return hvx_gemm_vf_fast(input_matrix1, input_matrix2, output, n, m);
    }

    int32_t leftover = m & 31;
    int32_t leftover_size = leftover * sizeof(float);
    int32_t needs_unroll = is_aligned(input_matrix2, VLEN) && leftover == 0;
    int32_t vectors_in_rounddown = m / 32 - needs_unroll;

    HVX_Vector sline1p, sline1c, sline2p, sline2c, sline1, sline2;
    HVX_Vector temp, zero;
    qhl_hvx_vector_array sout;

    HVX_Vector *iptr1, *iptr2;

    float *matrix2_row_address, *matrix2_trans_col_address;

    zero = Q6_V_vzero();

    for (int32_t ncnt = 0; ncnt < n; ++ncnt)
    {
        matrix2_trans_col_address = input_matrix2 + ncnt*m;
        if (ncnt + 1 < n)
        {
            for (uint32_t i = 0; i < n; i += 16)
            {
                float *addr = input_matrix1 + (ncnt + 1) * n + i;
                Q6_dcfetch_A(addr);
            }
        }

        for (uint32_t mcnt = ncnt; mcnt < n; mcnt++)
        {
            matrix2_row_address = input_matrix2 + (mcnt * m);
            iptr1 = ((HVX_Vector *)matrix2_row_address);
            iptr2 = (HVX_Vector*)matrix2_trans_col_address;
            sout.vector = Q6_V_vzero();
            sline1p = *iptr1++;
            sline2p = *iptr2++;

            for (int32_t kcnt = vectors_in_rounddown - 1; kcnt > 0; kcnt--)
            {
                sline1c = *iptr1++;
                sline1 = Q6_V_valign_VVR(sline1c, sline1p, (uint32_t)matrix2_row_address);

                sline2c = *iptr2++;
                sline2 = Q6_V_valign_VVR(sline2c, sline2p, (uint32_t)matrix2_trans_col_address);

                temp = Q6_Vqf32_vmpy_VsfVsf(sline1, sline2);
                sout.vector = Q6_Vqf32_vadd_Vqf32Vqf32(sout.vector, temp);
                sline1p = sline1c;
                sline2p = sline2c;
            }
            if (vectors_in_rounddown > 0)
            {
                sline1c = is_aligned(iptr1, VLEN) && leftover == 0 ? sline1p:*iptr1++;
                sline2c = is_aligned(iptr2, VLEN) && leftover == 0 ? sline2p:*iptr2++;
                sline1  = Q6_V_valign_VVR(sline1c, sline1p, (uint32_t)matrix2_row_address);
                sline2  = Q6_V_valign_VVR(sline2c, sline2p, (uint32_t)matrix2_trans_col_address);

                temp = Q6_Vqf32_vmpy_VsfVsf(sline1, sline2);
                sout.vector = Q6_Vqf32_vadd_Vqf32Vqf32(sout.vector, temp);

                sline1p = sline1c;
                sline2p = sline2c;
            }

            if(leftover > 0) {
                sline1c = (is_in_one_chunk(iptr1, leftover_size, VLEN)
                               ? sline1p
                               : *iptr1++);
                sline2c = (is_in_one_chunk(iptr2, leftover_size, VLEN)
                               ? sline2p
                               : *iptr2++);
                sline1  = Q6_V_valign_VVR(sline1c, sline1p, (uint32_t)matrix2_row_address);
                sline2  = Q6_V_valign_VVR(sline2c, sline2p, (uint32_t)matrix2_trans_col_address);

                sline1 = Q6_V_valign_VVR(sline1, zero, leftover_size);
                sline2 = Q6_V_valign_VVR(sline2, zero, leftover_size);

                temp = Q6_Vqf32_vmpy_VsfVsf(sline1, sline2);
                sout.vector = Q6_Vqf32_vadd_Vqf32Vqf32(sout.vector, temp);
            }
            for (int32_t i = 64; i >= 4; i >>= 1)
            {
                sout.vector = Q6_Vqf32_vadd_Vqf32Vqf32(sout.vector,
                                                Q6_V_vlalign_VVR(sout.vector, zero, i));
            }
            sout.vector = Q6_Vsf_equals_Vqf32(sout.vector);

            output[ncnt*n+mcnt] = input_matrix1[ncnt*n+mcnt] - sout.float32_array[31];
            output[mcnt*n+ncnt] = input_matrix1[ncnt*n+mcnt] - sout.float32_array[31];
        }
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 && __HVX_ARCH__ < 79 */
