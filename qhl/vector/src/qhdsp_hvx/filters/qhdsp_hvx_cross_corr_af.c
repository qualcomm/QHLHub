/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhdsp_hvx_cross_corr_af.c

@brief
    Computes cross-correlation of two real float signals across lags
    0..max_lag.

    Function prototype
        int32_t qhdsp_hvx_cross_corr_af(const float *restrict a,
                                        const float *restrict b,
                                        float *restrict result,
                                        uint32_t n,
                                        uint32_t max_lag)

    result[lag] = sum(a[i] * b[i+lag]) for i=0..n-lag-1, lag=0..max_lag.
    b must contain at least (n+max_lag) valid elements.

=============================================================================**/
#if __HVX_ARCH__ >= 68

#include "hvx_internal.h"

#ifndef VLEN
#define VLEN 128
#endif

#define QFLOATS_PER_VEC (VLEN/sizeof(float))

int32_t qhdsp_hvx_cross_corr_af(const float *restrict a,
                                const float *restrict b,
                                float *restrict result,
                                uint32_t n,
                                uint32_t max_lag)
{
    if ((a == NULL) || (b == NULL) || (result == NULL) ||
        ((uint32_t) a & (VLEN-1)) || ((uint32_t) b & (VLEN-1)) ||
        ((uint32_t) result & (VLEN-1)) || (n == 0))
    {
        return -1;
    }

    uint32_t stride = QFLOATS_PER_VEC;  /* 32 floats per vector */
    HVX_Vector zero_v = Q6_V_vzero();
    HVX_Vector zero_qf = Q6_Vqf32_vadd_VsfVsf(zero_v, zero_v);

    /* Process lags in batches of stride (32). */
    for (uint32_t lag_base = 0; lag_base <= max_lag; lag_base += stride)
    {
        uint32_t lags_in_batch = (lag_base + stride <= max_lag + 1) ? stride : (max_lag + 1 - lag_base);

        HVX_Vector acc_qf = zero_qf;

        /* Find minimum valid_len across all lags in this batch. */
        int32_t min_valid_len = (int32_t)n - (int32_t)(lag_base + lags_in_batch - 1);
        uint32_t compute_range = (min_valid_len > 0) ? (uint32_t)min_valid_len : 0;
        int32_t extended_len = (int32_t)n - (int32_t)lag_base;
        uint32_t extended_range = (extended_len > 0) ? (uint32_t)extended_len : 0;

        /* Compute cross-correlation for all lags in this batch simultaneously. */
        for (uint32_t i = 0; i < compute_range; i++)
        {
            float a_val = a[i];
            HVX_Vector a_vec_sf = Q6_V_vsplat_R(*(int *)&a_val);
            HVX_Vector a_vec_qf = Q6_Vqf32_vadd_VsfVsf(a_vec_sf, zero_v);

            HVX_Vector b_vec_sf = *(const HVX_UVector *)(b + i + lag_base);
            HVX_Vector b_vec_qf = Q6_Vqf32_vadd_VsfVsf(b_vec_sf, zero_v);

            HVX_Vector prod = Q6_Vqf32_vmpy_Vqf32Vqf32(a_vec_qf, b_vec_qf);
            acc_qf = Q6_Vqf32_vadd_Vqf32Vqf32(acc_qf, prod);
        }

        /* Handle remaining elements where some lags go out of bounds. */
        for (uint32_t i = compute_range; i < extended_range; i++)
        {
            float a_val = a[i];
            HVX_Vector a_vec_sf = Q6_V_vsplat_R(*(int *)&a_val);
            HVX_Vector a_vec_qf = Q6_Vqf32_vadd_VsfVsf(a_vec_sf, zero_v);

            HVX_Vector b_vec_sf = *(const HVX_UVector *)(b + i + lag_base);

            /* Mask: valid for lag k if i < n - (lag_base + k), i.e., k < n - lag_base - i.
             * Masking is done on the sf value so the select stays type-consistent. */
            uint32_t valid_lags = n - lag_base - i;
            uint32_t valid_bytes = valid_lags * (uint32_t)sizeof(float);
            HVX_VectorPred pred = Q6_Q_vsetq2_R(valid_bytes);
            b_vec_sf = Q6_V_vmux_QVV(pred, b_vec_sf, zero_v);
            HVX_Vector b_vec_qf = Q6_Vqf32_vadd_VsfVsf(b_vec_sf, zero_v);

            HVX_Vector prod = Q6_Vqf32_vmpy_Vqf32Vqf32(a_vec_qf, b_vec_qf);
            acc_qf = Q6_Vqf32_vadd_Vqf32Vqf32(acc_qf, prod);
        }

        HVX_Vector acc_sf = Q6_Vsf_equals_Vqf32(acc_qf);

        uint32_t store_bytes = lags_in_batch * (uint32_t)sizeof(float);
        HVX_VectorPred pred = Q6_Q_vsetq2_R(store_bytes);
        Q6_vmem_QRIV(pred, (HVX_Vector *)(result + lag_base), acc_sf);
    }

    return 0;
}
#endif /* __HVX_ARCH__ >= 68 */
