/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_matrix_matrix_mpy_aqf32.c

@brief
    HVX function that calculates product of two 32-bit qfloat input matrices (GEMM) and
    stores the result in the 32-bit qfloat output matrix.

    Function prototype
        int32_t qhblas_hvx_matrix_matrix_mpy_aqf32(qf32_t *input_matrix1,
                                                qf32_t *input_matrix2,
                                                qf32_t *output,
                                                uint32_t m,
                                                uint32_t k,
                                                uint32_t n);

=============================================================================**/

#if __HVX_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79

#include <stddef.h>

#include "hvx_internal.h"
#include "qhblas_hvx.h"

static int32_t
hvx_gemm_vf_fast(qf32_t *restrict input_matrix1,
                 qf32_t *restrict input_matrix2,
                 qf32_t *restrict output,
                 uint32_t m,
                 uint32_t k,
                 uint32_t n)
{
    HVX_Vector *iptr1;
    HVX_Vector *optr;
    HVX_Vector sline1, sline2, temp, sout;
    int32_t vectors_in_rounddown = n / 32;
    qf32_t *output_row_address;
    qf32_t *matrix2_row_address;

    for (int32_t ncnt = 0; ncnt < vectors_in_rounddown; ++ncnt)
    {
        for (uint32_t mcnt = 0; mcnt < m; mcnt++)
        {
            sout = Q6_V_vzero();
            output_row_address = output + (mcnt * n);
            optr = ((HVX_Vector *)output_row_address) + ncnt;

            if (mcnt + 1 < m)
            {
                for (uint32_t i = 0; i < k; i += 16)
                {
                    qf32_t *addr = input_matrix1 + (mcnt + 1) * k + i;
                    Q6_dcfetch_A(addr);
                }
            }

            for (uint32_t kcnt = 0; kcnt < k; kcnt++)
            {
                matrix2_row_address = input_matrix2 + (kcnt * n);
                iptr1 = ((HVX_Vector *)matrix2_row_address) + ncnt;
                sline1 = *iptr1++;

                sline2 = Q6_V_vsplat_R(input_matrix1[mcnt * k + kcnt]);

                temp = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
                sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, temp);
            }
            *optr = sout;
        }
    }

    return 0;
}

int32_t
qhblas_hvx_matrix_matrix_mpy_aqf32(qf32_t *restrict input_matrix1,
                                qf32_t *restrict input_matrix2,
                                qf32_t *restrict output,
                                uint32_t m,
                                uint32_t k,
                                uint32_t n)
{
    if (input_matrix1 == NULL || input_matrix2 == NULL || output == NULL || m == 0 || k == 0 || n == 0)
    {
        return -1;
    }

    if (((uint32_t)input_matrix2 & (VLEN-1)) == 0 && ((uint32_t)output & (VLEN-1)) == 0 && (n & 31) == 0)
    {
        return hvx_gemm_vf_fast(input_matrix1, input_matrix2, output, m, k, n);
    }

    int32_t leftover = n & 31;
    int32_t leftover_size = leftover * sizeof(qf32_t);
    int32_t needs_unroll = is_aligned(input_matrix2, VLEN) && leftover == 0;
    int32_t vectors_in_rounddown = n / 32 - needs_unroll;

    HVX_Vector sline1p, sline1c, sline1, sline2;
    HVX_Vector sout, temp;

    HVX_Vector *iptr1;
    HVX_Vector *optr;
    // current element from input_matrix1
    int32_t element;

    qf32_t *output_row_address;
    qf32_t *matrix2_row_address;

    for (int32_t ncnt = 0; ncnt < vectors_in_rounddown; ++ncnt)
    {
        for (uint32_t mcnt = 0; mcnt < m; mcnt++)
        {
            sout = Q6_V_vzero();
            output_row_address = output + (mcnt * n);
            optr = ((HVX_Vector *)output_row_address) + ncnt;

            for (uint32_t kcnt = 0; kcnt < k; kcnt++)
            {
                matrix2_row_address = input_matrix2 + (kcnt * n);
                iptr1 = ((HVX_Vector *)matrix2_row_address) + ncnt;
                sline1p = *iptr1++;
                sline1c = *iptr1;
                sline1 = Q6_V_valign_VVR(sline1c, sline1p, (uint32_t)matrix2_row_address);

                //element = float_to_bits(input_matrix1[mcnt * k + kcnt]);
                element = input_matrix1[mcnt * k + kcnt];
                sline2 = Q6_V_vsplat_R(element);

                temp = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
                sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, temp);
            }
            vmemu(optr) = sout;
        }
    }

    // Unroll once to avoid out-of-boundary load.
    if (needs_unroll)
    {
        for (uint32_t mcnt = 0; mcnt < m; mcnt++)
        {
            sout = Q6_V_vzero();
            output_row_address = output + (mcnt * n);
            optr = ((HVX_Vector *)output_row_address) + vectors_in_rounddown;

            for (uint32_t kcnt = 0; kcnt < k; kcnt++)
            {
                matrix2_row_address = input_matrix2 + (kcnt * n);
                iptr1 = ((HVX_Vector *)matrix2_row_address) + vectors_in_rounddown;
                sline1 = *iptr1;

                //element = float_to_bits(input_matrix1[mcnt * k + kcnt]);
                element = input_matrix1[mcnt * k + kcnt];
                sline2 = Q6_V_vsplat_R(element);

                temp = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
                sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, temp);
            }
            vmemu(optr) = sout;
        }
    }

    if (leftover > 0)
    {
        for (uint32_t mcnt = 0; mcnt < m; mcnt++)
        {
            sout = Q6_V_vzero();
            output_row_address = output + (mcnt * n);
            optr = ((HVX_Vector *)output_row_address) + vectors_in_rounddown;

            for (uint32_t kcnt = 0; kcnt < k; kcnt++)
            {
                matrix2_row_address = input_matrix2 + (kcnt * n);
                iptr1 = ((HVX_Vector *)matrix2_row_address) + vectors_in_rounddown;
                sline1p = *iptr1++;
                sline1c = (is_in_one_chunk(iptr1, leftover_size, VLEN)
                               ? sline1p
                               : *iptr1);
                sline1 = Q6_V_valign_VVR(sline1c, sline1p, (uint32_t)matrix2_row_address);

                //element = float_to_bits(input_matrix1[mcnt * k + kcnt]);
                element = input_matrix1[mcnt * k + kcnt];
                sline2 = Q6_V_vsplat_R(element);

                temp = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
                sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, temp);
            }
            vstu_variable(optr, leftover_size, sout);
        }
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79 */
