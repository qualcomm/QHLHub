/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_matrix_matrix_mpy_af.c

@brief
    HVX function that calculates product of two 32-bit float input matrices (GEMM) and
    stores the result in the 32-bit float output matrix.

    Function prototype
        int32_t qhblas_hvx_matrix_matrix_mpy_af(float *input_matrix1,
                                                float *input_matrix2,
                                                float *output,
                                                uint32_t m,
                                                uint32_t k,
                                                uint32_t n);

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>

#include "hvx_internal.h"

static inline int32_t float_to_bits(float input)
{
    union {
        float f;
        int32_t i;
    } fp32 = {.f = input};
    return fp32.i;
}

static int32_t
hvx_gemm_vf_fast(float *restrict input_matrix1,
                 float *restrict input_matrix2,
                 float *restrict output,
                 uint32_t m,
                 uint32_t k,
                 uint32_t n)
{
    HVX_Vector *iptr1;
    HVX_Vector *optr;
    HVX_Vector sline1, sline2, temp, sout;
    int32_t vectors_in_rounddown = n / 32;
    float *output_row_address;
    float *matrix2_row_address;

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
                    float *addr = input_matrix1 + (mcnt + 1) * k + i;
                    Q6_dcfetch_A(addr);
                }
            }

            for (uint32_t kcnt = 0; kcnt < k; kcnt++)
            {
                matrix2_row_address = input_matrix2 + (kcnt * n);
                iptr1 = ((HVX_Vector *)matrix2_row_address) + ncnt;
                sline1 = *iptr1++;

                sline2 = Q6_V_vsplat_R(float_to_bits(input_matrix1[mcnt * k + kcnt]));

                temp = Q6_Vqf32_vmpy_VsfVsf(sline1, sline2);
                sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, temp);
            }
            *optr = Q6_Vsf_equals_Vqf32(sout);
        }
    }

    return 0;
}

int32_t
qhblas_hvx_matrix_matrix_mpy_af(float *restrict input_matrix1,
                                float *restrict input_matrix2,
                                float *restrict output,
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
    int32_t leftover_size = leftover * sizeof(float);
    int32_t needs_unroll = is_aligned(input_matrix2, VLEN) && leftover == 0;
    int32_t vectors_in_rounddown = n / 32 - needs_unroll;

    HVX_Vector sline1p, sline1c, sline1, sline2;
    HVX_Vector sout, temp;

    HVX_Vector *iptr1;
    HVX_Vector *optr;
    // current element from input_matrix1
    int32_t element;

    float *output_row_address;
    float *matrix2_row_address;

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

                element = float_to_bits(input_matrix1[mcnt * k + kcnt]);
                sline2 = Q6_V_vsplat_R(element);

                temp = Q6_Vqf32_vmpy_VsfVsf(sline1, sline2);
                sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, temp);
            }
            vmemu(optr) = Q6_Vsf_equals_Vqf32(sout);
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

                element = float_to_bits(input_matrix1[mcnt * k + kcnt]);
                sline2 = Q6_V_vsplat_R(element);

                temp = Q6_Vqf32_vmpy_VsfVsf(sline1, sline2);
                sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, temp);
            }
            vmemu(optr) = Q6_Vsf_equals_Vqf32(sout);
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

                element = float_to_bits(input_matrix1[mcnt * k + kcnt]);
                sline2 = Q6_V_vsplat_R(element);

                temp = Q6_Vqf32_vmpy_VsfVsf(sline1, sline2);
                sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, temp);
            }
            vstu_variable(optr, leftover_size, Q6_Vsf_equals_Vqf32(sout));
        }
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
