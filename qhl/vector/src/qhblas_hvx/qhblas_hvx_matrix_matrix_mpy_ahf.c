/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_matrix_matrix_mpy_ahf.c

@brief
    HVX function that calculates product of two 16-bit float input matrices (GEMM) and
    stores the result in the 16-bit float output matrix.

    Function prototype
        int32_t qhblas_hvx_matrix_matrix_mpy_ahf(__fp16 *input_matrix1,
                                                 __fp16 *input_matrix2,
                                                 __fp16 *output,
                                                 uint32_t m,
                                                 uint32_t k,
                                                 uint32_t n);

=============================================================================**/

#if __HVX_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79

#include <stddef.h>

#include "qhblas_hvx.h"
#include "hvx_internal.h"

static inline int16_t float16_to_bits(__fp16 *input)
{
    union {
        __fp16 f;
        int16_t i;
    } fp16 = {.f = *input};
    return fp16.i;
}

static int32_t
hvx_gemm_vhf_fast(__fp16 *restrict input_matrix1,
                  __fp16 *restrict input_matrix2,
                  __fp16 *restrict output,
                  uint32_t m,
                  uint32_t k,
                  uint32_t n)
{
    HVX_Vector *iptr1;
    HVX_Vector *optr;
    HVX_Vector sline1, sline2, temp, sout;
    int32_t vectors_in_rounddown = n / 64;
    __fp16 *output_row_address;
    __fp16 *matrix2_row_address;

    for (int32_t ncnt = 0; ncnt < vectors_in_rounddown; ++ncnt)
    {
        for (uint32_t mcnt = 0; mcnt < m; mcnt++)
        {
            sout = Q6_V_vzero();
            output_row_address = output + (mcnt * n);
            optr = ((HVX_Vector *)output_row_address) + ncnt;

            if (mcnt + 1 < m)
            {
                for (uint32_t i = 0; i < k; i += 32)
                {
                    __fp16 *addr = input_matrix1 + (mcnt + 1) * k + i;
                    Q6_dcfetch_A(addr);
                }
            }

            for (uint32_t kcnt = 0; kcnt < k; kcnt++)
            {
                matrix2_row_address = input_matrix2 + (kcnt * n);
                iptr1 = ((HVX_Vector *)matrix2_row_address) + ncnt;
                sline1 = *iptr1++;

                sline2 = Q6_Vh_vsplat_R(float16_to_bits(&input_matrix1[mcnt * k + kcnt]));

                temp = Q6_Vqf16_vmpy_VhfVhf(sline1, sline2);
                sout = Q6_Vqf16_vadd_Vqf16Vqf16(sout, temp);
            }
            *optr = Q6_Vhf_equals_Vqf16(sout);
        }
    }

    return 0;
}

int32_t
qhblas_hvx_matrix_matrix_mpy_ahf(__fp16 *restrict input_matrix1,
                                 __fp16 *restrict input_matrix2,
                                 __fp16 *restrict output,
                                 uint32_t m,
                                 uint32_t k,
                                 uint32_t n)
{
    if (input_matrix1 == NULL || input_matrix2 == NULL || output == NULL || m == 0 || k == 0 || n == 0)
    {
        return -1;
    }

    if (((uint32_t)input_matrix2 & (VLEN-1)) == 0 && ((uint32_t)output & (VLEN-1)) == 0 && (n & 63) == 0)
    {
        return hvx_gemm_vhf_fast(input_matrix1, input_matrix2, output, m, k, n);
    }

    int32_t leftover = n & 63;
    int32_t leftover_size = leftover * sizeof(__fp16);
    int32_t needs_unroll = is_aligned(input_matrix2, VLEN) && leftover == 0;
    int32_t vectors_in_rounddown = n / 64 - needs_unroll;

    HVX_Vector sline1p, sline1c, sline1, sline2;
    HVX_Vector sout, temp;

    HVX_Vector *iptr1;
    HVX_Vector *optr;
    // current element from input_matrix1
    int16_t element;

    __fp16 *output_row_address;
    __fp16 *matrix2_row_address;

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

                element = float16_to_bits(&input_matrix1[mcnt * k + kcnt]);
                sline2 = Q6_Vh_vsplat_R(element);

                temp = Q6_Vqf16_vmpy_VhfVhf(sline1, sline2);
                sout = Q6_Vqf16_vadd_Vqf16Vqf16(sout, temp);
            }
            vmemu(optr) = Q6_Vhf_equals_Vqf16(sout);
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

                element = float16_to_bits(&input_matrix1[mcnt * k + kcnt]);
                sline2 = Q6_Vh_vsplat_R(element);

                temp = Q6_Vqf16_vmpy_VhfVhf(sline1, sline2);
                sout = Q6_Vqf16_vadd_Vqf16Vqf16(sout, temp);
            }
            vmemu(optr) = Q6_Vhf_equals_Vqf16(sout);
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

                element = float16_to_bits(&input_matrix1[mcnt * k + kcnt]);
                sline2 = Q6_Vh_vsplat_R(element);

                temp = Q6_Vqf16_vmpy_VhfVhf(sline1, sline2);
                sout = Q6_Vqf16_vadd_Vqf16Vqf16(sout, temp);
            }
            vstu_variable(optr, leftover_size, Q6_Vhf_equals_Vqf16(sout));
        }
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79 */
