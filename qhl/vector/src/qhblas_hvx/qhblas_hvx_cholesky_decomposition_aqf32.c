/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_cholesky_decomposition_aqf32.c

@brief
    HVX function that calculates Cholesky decomposition of 32-bit qfloat
    input matrix and stores the result in the 32-bit qfloat output matrix.

    Function prototype
        int32_t qhblas_hvx_cholesky_decomposition_af(qf32_t *restrict input_matrix,
                                                     qf32_t *restrict output,
                                                     uint32_t size);

=============================================================================**/

#if __HVX_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79

#include "hvx_internal.h"
#include "qhmath.h"
#include "qhmath_hvx.h"
#include <stdio.h>

#define BLOCK_SIZE (8 * 1024 / 128) // vector chunks
#define L2FETCH_AHEAD (BLOCK_SIZE)

typedef uint32_t qf32_t;


int32_t qhblas_hvx_cholesky_decomposition_aqf32(
    qf32_t *restrict input,
    qf32_t *restrict output,
    uint32_t m)
{
    if ((input == NULL) || (output == NULL) || (m == 0))
    {
        return -1;
    }

    HVX_Vector *iptr1;
    HVX_Vector *iptr2;
    HVX_Vector sline1p, sline1c, sline1, sline2p, sline2c, sline2;
    HVX_Vector sout, smpy, zero;
    int32_t block, l2fetch_block;
    int32_t leftover;
    int32_t vectors_in_rounddown;
    int32_t leftover_size;
    qf32_t *output_row_address1;
    qf32_t *output_row_address2;

    zero = Q6_V_vzero();

    for (int i = 0; i < m; ++i)
    {
        for (int j = 0; j < (i + 1); ++j)
        {
            output_row_address1 = output + i * m;
            output_row_address2 = output + j * m;
            iptr1 = (HVX_Vector *)output_row_address1;
            iptr2 = (HVX_Vector *)output_row_address2;
            leftover = j & 31;
            vectors_in_rounddown = j / 32;
            leftover_size = leftover * sizeof(uint32_t);

            sline1p = *iptr1++;
            sline2p = *iptr2++;
            sout = Q6_V_vzero();

            for (int32_t i = vectors_in_rounddown - 1; i > 0; i -= BLOCK_SIZE)
            {
                block = Q6_R_min_RR(i, BLOCK_SIZE);
                l2fetch_block = Q6_R_min_RR(i - L2FETCH_AHEAD, BLOCK_SIZE);

                if (l2fetch_block > 0)
                {
                    l2fetch(iptr1 + L2FETCH_AHEAD, 128, 128, l2fetch_block, 0);
                    l2fetch(iptr2 + L2FETCH_AHEAD, 128, 128, l2fetch_block, 0);
                }

                for (int32_t j = 0; j < block; ++j)
                {
                    sline1c = *iptr1++;
                    sline2c = *iptr2++;
                    sline1 = Q6_V_valign_VVR(sline1c, sline1p,
                                             (size_t)output_row_address1);
                    sline2 = Q6_V_valign_VVR(sline2c, sline2p,
                                             (size_t)output_row_address2);

                    smpy = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
                    sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, smpy);

                    sline1p = sline1c;
                    sline2p = sline2c;
                }
            }

            // Unroll once to avoid out-of-boundary load.
            if (vectors_in_rounddown > 0)
            {
                sline1c = is_aligned(iptr1, 128) && leftover == 0
                              ? sline1p
                              : *iptr1++;
                sline2c = is_aligned(iptr2, 128) && leftover == 0
                              ? sline2p
                              : *iptr2++;
                sline1 = Q6_V_valign_VVR(sline1c, sline1p,
                                         (size_t)output_row_address1);
                sline2 = Q6_V_valign_VVR(sline2c, sline2p,
                                         (size_t)output_row_address2);

                smpy = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
                sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, smpy);

                sline1p = sline1c;
                sline2p = sline2c;
            }

            // Handle leftover elements.
            if (leftover > 0)
            {
                sline1c = (is_in_one_chunk(iptr1, leftover_size, 128)
                               ? sline1p
                               : *iptr1++);
                sline2c = (is_in_one_chunk(iptr2, leftover_size, 128)
                               ? sline2p
                               : *iptr2++);
                sline1 = Q6_V_valign_VVR(sline1c, sline1p,
                                         (size_t)output_row_address1);
                sline2 = Q6_V_valign_VVR(sline2c, sline2p,
                                         (size_t)output_row_address2);

                // Fill unused data with zeros.
                sline1 = Q6_V_valign_VVR(sline1, zero, leftover_size);
                sline2 = Q6_V_valign_VVR(sline2, zero, leftover_size);

                smpy = Q6_Vqf32_vmpy_Vqf32Vqf32(sline1, sline2);
                sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout, smpy);
            }

            for (int32_t i = 64; i >= 4; i >>= 1)
            {
                sout = Q6_Vqf32_vadd_Vqf32Vqf32(sout,
                                                Q6_V_vlalign_VVR(sout, zero, i));
            }

            HVX_Vector sout_qf32 = sout;
            sout = Q6_Vsf_equals_Vqf32(sout);

            qhl_hvx_vector_array out_qf32;
            qhl_hvx_vector_array diff_qf32;
            HVX_Vector in = Q6_V_vsplat_R(input[i*m+j]);
            diff_qf32.vector = Q6_Vqf32_vsub_Vqf32Vqf32(in, sout_qf32);

            if (i == j)
            {
                qhmath_hvx_sqrt_aqf32(&diff_qf32.qf32_array[31], &out_qf32.qf32_array[31], 32);
                output[i*m+j] = out_qf32.qf32_array[31];
            }
            else
            {
                qf32_t inv_out;
                qhmath_hvx_inv_aqf32(&output[j*m + j], &inv_out, 1);

                HVX_Vector inv_out_qf32 = Q6_V_vsplat_R(inv_out);
                out_qf32.vector = Q6_Vqf32_vmpy_Vqf32Vqf32(diff_qf32.vector, inv_out_qf32);
                output[i*m+j] = out_qf32.qf32_array[31];
            }
        }
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 && __HEXAGON_ARCH__ < 79 */
