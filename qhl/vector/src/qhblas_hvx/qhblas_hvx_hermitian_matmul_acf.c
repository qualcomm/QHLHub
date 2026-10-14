/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_hermitian_matmul_acf.c

@brief
    HVX function that calculates the product of a Hermitian complex input
    matrix and a general complex input matrix (C = H * B) and stores the
    result in the complex output matrix.

    Function prototype
        int32_t qhblas_hvx_hermitian_matmul_acf(float complex *restrict H,
                                                  float complex *restrict B,
                                                  float complex *restrict C,
                                                  uint32_t m,
                                                  uint32_t k,
                                                  uint32_t n);

    Reference C code

        for (i = 0; i < m; i++)
            for (j = 0; j < n; j++)
            {
                C[i*n+j] = 0;
                for (kk = 0; kk < k; kk++)
                    C[i*n+j] += H[i*k+kk] * B[kk*n+j];
            }

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include "qhblas_hvx.h"
#include "hvx_sf_math.h"

int32_t qhblas_hvx_hermitian_matmul_acf(
    float complex *restrict H,
    float complex *restrict B,
    float complex *restrict C,
    uint32_t m,
    uint32_t k,
    uint32_t n)
{
    if ((H == NULL) || (B == NULL) || (C == NULL) || (m == 0) || (k == 0) || (n == 0))
    {
        return -1;
    }

    const int32_t stride = VLEN / (int32_t)sizeof(float complex); /* 16 complex per vector */
    int32_t n_vecs = (int32_t)n / stride;
    int32_t n_tail = (int32_t)n % stride;

    HVX_Vector zero_v = Q6_V_vzero();

    for (uint32_t i = 0; i < m; i++)
    {
        const float complex *H_row = H + i * k;
        float complex *C_row = C + i * n;

        for (int32_t j_vec = 0; j_vec < n_vecs; j_vec++)
        {
            uint32_t j_base = (uint32_t)j_vec * (uint32_t)stride;

            /* Accumulate in sf: qf32 accumulators can lose normalization on v79+. */
            HVX_Vector acc_real = zero_v;
            HVX_Vector acc_imag = zero_v;

            for (uint32_t kk = 0; kk < k; kk++)
            {
                float complex h_elem = H_row[kk];
                const float complex *B_row = B + (size_t)kk * n + j_base;

                HVX_Vector b_interleaved = *(const HVX_UVector *)B_row;
                HVX_VectorPair b_dealt = Q6_W_vdeal_VVR(zero_v, b_interleaved, -4);
                HVX_Vector b_real_v = Q6_V_lo_W(b_dealt);
                HVX_Vector b_imag_v = Q6_V_hi_W(b_dealt);

                uint32_t h_real_bits = *((uint32_t *)&h_elem);
                uint32_t h_imag_bits = *(((uint32_t *)&h_elem) + 1);
                HVX_Vector h_real_v = Q6_V_vsplat_R(h_real_bits);
                HVX_Vector h_imag_v = Q6_V_vsplat_R(h_imag_bits);

                HVX_Vector prod_real = hvx_sf_sub(hvx_sf_mul(h_real_v, b_real_v), hvx_sf_mul(h_imag_v, b_imag_v));
                HVX_Vector prod_imag = hvx_sf_add(hvx_sf_mul(h_real_v, b_imag_v), hvx_sf_mul(h_imag_v, b_real_v));

                acc_real = hvx_sf_add(acc_real, prod_real);
                acc_imag = hvx_sf_add(acc_imag, prod_imag);
            }

            HVX_VectorPair result_pair = Q6_W_vshuff_VVR(acc_imag, acc_real, -4);
            HVX_Vector result_lo = Q6_V_lo_W(result_pair);

            *(HVX_UVector *)(C_row + j_base) = result_lo;
        }

        if (n_tail > 0)
        {
            uint32_t j_base = (uint32_t)n_vecs * (uint32_t)stride;
            uint32_t tail_bytes = (uint32_t)n_tail * (uint32_t)sizeof(float complex);

            /* Accumulate in sf: qf32 accumulators can lose normalization on v79+. */
            HVX_Vector acc_real = zero_v;
            HVX_Vector acc_imag = zero_v;

            for (uint32_t kk = 0; kk < k; kk++)
            {
                float complex h_elem = H_row[kk];
                const float complex *B_row = B + (size_t)kk * n + j_base;

                /* Partial load: never read past the end of the B row. */
                HVX_Vector b_interleaved = hvx_vload_partial(B_row, tail_bytes);
                HVX_VectorPair b_dealt = Q6_W_vdeal_VVR(zero_v, b_interleaved, -4);
                HVX_Vector b_real_v = Q6_V_lo_W(b_dealt);
                HVX_Vector b_imag_v = Q6_V_hi_W(b_dealt);

                uint32_t h_real_bits = *((uint32_t *)&h_elem);
                uint32_t h_imag_bits = *(((uint32_t *)&h_elem) + 1);
                HVX_Vector h_real_v = Q6_V_vsplat_R(h_real_bits);
                HVX_Vector h_imag_v = Q6_V_vsplat_R(h_imag_bits);

                HVX_Vector prod_real = hvx_sf_sub(hvx_sf_mul(h_real_v, b_real_v), hvx_sf_mul(h_imag_v, b_imag_v));
                HVX_Vector prod_imag = hvx_sf_add(hvx_sf_mul(h_real_v, b_imag_v), hvx_sf_mul(h_imag_v, b_real_v));

                acc_real = hvx_sf_add(acc_real, prod_real);
                acc_imag = hvx_sf_add(acc_imag, prod_imag);
            }

            HVX_VectorPair result_pair = Q6_W_vshuff_VVR(acc_imag, acc_real, -4);
            HVX_Vector result_lo = Q6_V_lo_W(result_pair);

            /* C_row + j_base is generally unaligned; an aligned predicated store would
             * land on the wrong address, so use the unaligned variable-length store. */
            vstu_variable(C_row + j_base, tail_bytes, result_lo);
        }
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
