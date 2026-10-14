/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_cholesky_decomposition_aw.c

@brief
    HVX function that calculates Cholesky decomposition of 32-bit input matrix
    and stores the result in the 32-bit output matrix.

    Function prototype
        int32_t qhblas_hvx_cholesky_decomposition_aw(int32_t *restrict input_matrix,
                                                     int32_t *restrict output,
                                                     uint32_t size);

=============================================================================**/

#include "hvx_internal.h"
#include "qhmath.h"

#define BLOCK_SIZE (8 * 1024 / VLEN) // vector chunks
#define L2FETCH_AHEAD (BLOCK_SIZE)

int32_t qhblas_hvx_cholesky_decomposition_aw(
    int32_t *restrict input,
    int32_t *restrict output,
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
    int32_t __attribute__((aligned(VLEN))) tmp_buf[32];
    int32_t block, l2fetch_block;
    int32_t leftover;
    int32_t vectors_in_rounddown;
    int32_t leftover_size;
    int32_t sum;
    float float_sum;
    int32_t *output_row_address1;
    int32_t *output_row_address2;

    zero = Q6_V_vzero();

    for (int i = 0; i < m; ++i)
    {
        for (int j = 0; j < (i + 1); ++j)
        {
            sum = 0;

            output_row_address1 = output + i * m;
            output_row_address2 = output + j * m;
            iptr1 = (HVX_Vector *)output_row_address1;
            iptr2 = (HVX_Vector *)output_row_address2;
            leftover = j & 31;
            vectors_in_rounddown = j / 32;
            leftover_size = leftover * sizeof(int32_t);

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
                                             (size_t)output_row_address1);
                    sline2 = Q6_V_valign_VVR(sline2c, sline2p,
                                             (size_t)output_row_address2);

                    smpy = Q6_Vw_vmpy_VwVw_s1_rnd_sat(sline1, sline2);
                    sout = Q6_Vw_vadd_VwVw(sout, smpy);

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
                                         (size_t)output_row_address1);
                sline2 = Q6_V_valign_VVR(sline2c, sline2p,
                                         (size_t)output_row_address2);

                smpy = Q6_Vw_vmpy_VwVw_s1_rnd_sat(sline1, sline2);
                sout = Q6_Vw_vadd_VwVw(sout, smpy);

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
                                         (size_t)output_row_address1);
                sline2 = Q6_V_valign_VVR(sline2c, sline2p,
                                         (size_t)output_row_address2);

                // Fill unused data with zeros.
                sline1 = Q6_V_valign_VVR(sline1, zero, leftover_size);
                sline2 = Q6_V_valign_VVR(sline2, zero, leftover_size);

                smpy = Q6_Vw_vmpy_VwVw_s1_rnd_sat(sline1, sline2);
                sout = Q6_Vw_vadd_VwVw(sout, smpy);
            }

            for (int32_t i = 64; i >= 4; i >>= 1)
            {
                sout = Q6_Vw_vadd_VwVw(sout, Q6_V_vlalign_VVR(sout, zero, i));
            }

            *(HVX_Vector *)tmp_buf = sout;
            sum = tmp_buf[31];

            if (i == j)
            {
                sum = input[i * m + i] - sum;
                float_sum = (float)sum / (float)2147483648UL;
                float_sum = qhmath_sqrt_f(float_sum) * (float)2147483648UL;
                output[i * m + j] = (int32_t)float_sum;
            }
            else
            {
                sum = input[i * m + j] - sum;
                float_sum = (float)sum / (float)2147483648UL;
                float_sum = float_sum / ((float)output[j * m + j] / (float)2147483648UL);
                float_sum *= 2147483648UL;
                output[i * m + j] = (int32_t)float_sum;
            }
        }
    }

    return 0;
}
