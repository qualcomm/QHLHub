/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_back_substitution_aqf32.c

@brief
    HVX function that calculates back substitution of 32-bit qfloat32
    input matrix and stores the result in the 32-bit qf32 output matrix.

    Function prototype
        int32_t qhblas_hvx_back_substitution_aqf32(qf32_t *restrict input1,
                                                   qf32_t *restrict input2,
                                                   qf32_t *restrict output,
                                                   uint32_t size);

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include "hvx_internal.h"
#include "qhmath.h"
#include "qhmath_hvx.h"

#define BLOCK_SIZE (8 * 1024 / VLEN) // vector chunks
#define L2FETCH_AHEAD (BLOCK_SIZE)

int32_t qhblas_hvx_back_substitution_aqf32(qf32_t *restrict input1, qf32_t *restrict input2, qf32_t *restrict output, uint32_t m)
{
    if ((input1 == NULL) || (input2 == NULL) || (output == NULL) || (m == 0))
    {
        return -1;
    }

    HVX_Vector *iptr1;
    HVX_Vector *iptr2;
    HVX_Vector sline1p, sline1c, sline1, sline2p, sline2c, sline2;
    HVX_Vector sout, smpy, zero;
    qhl_hvx_vector_array temp;
    int32_t block, l2fetch_block;
    int32_t leftover;
    int32_t vectors_in_rounddown;
    int32_t leftover_size;
    qf32_t *input1_row_address;
    qf32_t *input2_row_address;

    zero = Q6_V_vzero();

    int j = 1;

    for (int i = m-1; i >= 0; i--)
    {
        input1_row_address = input1 + i * m;
        input2_row_address = output;
        iptr1 = (HVX_Vector *)input1_row_address;
        iptr2 = (HVX_Vector *)input2_row_address;
        leftover = j & 31;
        vectors_in_rounddown = j / 32;
        leftover_size = leftover * sizeof(qf32_t);

        sline1p = *iptr1++;
        sline2p = *iptr2++;
        sout = Q6_V_vzero();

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
                sline1 = Q6_V_valign_VVR(sline1c, sline1p,
                        (size_t)input1_row_address);
                sline2 = Q6_V_valign_VVR(sline2c, sline2p,
                        (size_t)input2_row_address);

                smpy = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
                sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, smpy);

                sline1p = sline1c;
                sline2p = sline2c;
            }
        }

        // Unroll once to avoid out-of-boundary load.
        if (vectors_in_rounddown > 0)
        {
            sline1c = is_aligned(iptr1, VLEN) && leftover == 0
                ? sline1p
                : *iptr1++;
            sline2c = is_aligned(iptr2, VLEN) && leftover == 0
                ? sline2p
                : *iptr2++;
            sline1 = Q6_V_valign_VVR(sline1c, sline1p,
                    (size_t)input1_row_address);
            sline2 = Q6_V_valign_VVR(sline2c, sline2p,
                    (size_t)input2_row_address);

            smpy = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
            sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, smpy);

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
            sline1 = Q6_V_valign_VVR(sline1c, sline1p,
                    (size_t)input1_row_address);
            sline2 = Q6_V_valign_VVR(sline2c, sline2p,
                    (size_t)input2_row_address);

            // Fill unused data with zeros.
            sline1 = Q6_V_valign_VVR(sline1, zero, leftover_size);
            sline2 = Q6_V_valign_VVR(sline2, zero, leftover_size);

            smpy = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
            sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, smpy);
        }

        for (int32_t i = 64; i >= 4; i >>= 1)
        {
            // Shift an sf copy since v79+ does not preserve qf32 values across lane shifts.
            sout = Q6_Vqf32_vadd_Vqf32Vsf(sout,
                    Q6_V_vlalign_VVR(Q6_Vsf_equals_Vqf32(sout), zero, i));
        }

        HVX_Vector sout_qf32 = sout;
        HVX_Vector in = Q6_V_vsplat_R(input2[i]);
        HVX_Vector diff = Q6_Vqf32_vsub_Vqf32Vqf32(in, sout_qf32);

        qf32_t inv_input1;
        qhmath_hvx_inv_aqf32(&input1[i*m + i], &inv_input1, 1);
        HVX_Vector inv_input1_qf32 = Q6_V_vsplat_R(inv_input1);
        temp.vector = Q6_Vqf32_vmpy_Vqf32Vqf32(diff, inv_input1_qf32);
        output[i] = temp.qf32_array[31];
        j++;
    }

    return 0;

}
#endif
