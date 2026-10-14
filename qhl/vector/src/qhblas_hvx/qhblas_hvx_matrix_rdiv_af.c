/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_matrix_rdiv_af.c

@brief
    HVX function that solves xB = A for x (right matrix division) of two
    32-bit float input matrices, computed as x = A * B^-1 via partial-pivot
    LU decomposition of B followed by n forward/backward substitutions, and
    stores the result in the 32-bit float output matrix.

    Function prototype
        int32_t qhblas_hvx_matrix_rdiv_af(float *restrict input_matrix_a,
                                            float *restrict input_matrix_b,
                                            float *restrict output_matrix,
                                            float *restrict scratch,
                                            int32_t *restrict piv_scratch,
                                            uint32_t m,
                                            uint32_t n);

    scratch must point to a caller-allocated, VLEN-byte aligned buffer of
    2*n*n + 4*n floats, used as workspace (LU copy of B, B^-1, and four
    length-n working vectors). piv_scratch must point to a caller-allocated
    buffer of n int32_t values, used as the row-pivot permutation vector.

    Reference C code

        LU-decompose B (with partial pivoting)
        for (col = 0; col < n; col++)
        {
            solve B * Binv[:,col] = e_col   (forward + backward substitution)
        }
        X = A * Binv

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>
#include "hvx_internal.h"
#include "qhmath.h"

#define MATRIX_RDIV_SINGULAR_TOL 1e-10f

/* LU decomposition with partial pivoting (scalar, in-place on B_lu).
 * Matches upstream's own documented rationale: pivot search and row-swap
 * indexing here are irregular/scalar by nature; this stays a plain scalar
 * helper rather than a vectorized one. */
static void hvx_lu_decompose_scalar(float *restrict B_lu, int32_t *restrict piv, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++)
    {
        piv[i] = (int32_t)i;
    }

    for (uint32_t k = 0; k < n; k++)
    {
        float max_val = qhmath_abs_f(B_lu[k * n + k]);
        uint32_t max_idx = k;
        for (uint32_t i = k + 1; i < n; i++)
        {
            float val = qhmath_abs_f(B_lu[i * n + k]);
            if (val > max_val)
            {
                max_val = val;
                max_idx = i;
            }
        }

        if (max_idx != k)
        {
            int32_t tmp_piv = piv[k];
            piv[k] = piv[max_idx];
            piv[max_idx] = tmp_piv;

            for (uint32_t j = 0; j < n; j++)
            {
                float tmp = B_lu[k * n + j];
                B_lu[k * n + j] = B_lu[max_idx * n + j];
                B_lu[max_idx * n + j] = tmp;
            }
        }

        float pivot = B_lu[k * n + k];
        if (qhmath_abs_f(pivot) < MATRIX_RDIV_SINGULAR_TOL)
        {
            continue;
        }

        for (uint32_t i = k + 1; i < n; i++)
        {
            float factor = B_lu[i * n + k] / pivot;
            B_lu[i * n + k] = factor;
            for (uint32_t j = k + 1; j < n; j++)
            {
                B_lu[i * n + j] -= factor * B_lu[k * n + j];
            }
        }
    }
}

/* Forward substitution for one right-hand side; the outer recurrence is
 * sequential, the inner dot product is vectorized. */
static void hvx_forward_substitute_row(const float *restrict LU, const float *restrict b,
                                        float *restrict y, uint32_t n)
{
    int32_t stride = VLEN / (int32_t)sizeof(float);
    HVX_Vector zero_v = Q6_V_vzero();

    for (uint32_t i = 0; i < n; i++)
    {
        const float *L_row = LU + (size_t)i * n;
        HVX_Vector acc_qf = Q6_Vqf32_vadd_VsfVsf(zero_v, zero_v);

        uint32_t vec_end = (i / (uint32_t)stride) * (uint32_t)stride;
        uint32_t j = 0;
        for (; j < vec_end; j += (uint32_t)stride)
        {
            HVX_Vector vL = Q6_Vqf32_vadd_VsfVsf(*(const HVX_UVector *)(L_row + j), zero_v);
            HVX_Vector vy = Q6_Vqf32_vadd_VsfVsf(*(const HVX_UVector *)(y + j), zero_v);
            acc_qf = Q6_Vqf32_vadd_Vqf32Vqf32(acc_qf, Q6_Vqf32_vmpy_Vqf32Vqf32(vL, vy));
        }

        float sum = 0.0f;
        if (vec_end > 0)
        {
            float __attribute__((aligned(VLEN))) acc_arr[32];
            *(HVX_Vector *)acc_arr = Q6_Vsf_equals_Vqf32(acc_qf);
            for (int32_t kk = 0; kk < stride; kk++)
            {
                sum += acc_arr[kk];
            }
        }

        for (; j < i; j++)
        {
            sum += L_row[j] * y[j];
        }

        y[i] = b[i] - sum;
    }
}

static void hvx_backward_substitute_row(const float *restrict LU, const float *restrict y,
                                         float *restrict x, uint32_t n)
{
    int32_t stride = VLEN / (int32_t)sizeof(float);
    HVX_Vector zero_v = Q6_V_vzero();

    for (int32_t i = (int32_t)n - 1; i >= 0; i--)
    {
        const float *U_row = LU + (size_t)i * n;
        HVX_Vector acc_qf = Q6_Vqf32_vadd_VsfVsf(zero_v, zero_v);

        uint32_t j = (uint32_t)i + 1;
        uint32_t remaining = n - j;
        uint32_t vec_iters = remaining / (uint32_t)stride;
        uint32_t vec_end = j + vec_iters * (uint32_t)stride;

        for (; j < vec_end; j += (uint32_t)stride)
        {
            HVX_Vector vU = Q6_Vqf32_vadd_VsfVsf(*(const HVX_UVector *)(U_row + j), zero_v);
            HVX_Vector vx = Q6_Vqf32_vadd_VsfVsf(*(const HVX_UVector *)(x + j), zero_v);
            acc_qf = Q6_Vqf32_vadd_Vqf32Vqf32(acc_qf, Q6_Vqf32_vmpy_Vqf32Vqf32(vU, vx));
        }

        float sum = 0.0f;
        if (vec_iters > 0)
        {
            float __attribute__((aligned(VLEN))) acc_arr[32];
            *(HVX_Vector *)acc_arr = Q6_Vsf_equals_Vqf32(acc_qf);
            for (int32_t kk = 0; kk < stride; kk++)
            {
                sum += acc_arr[kk];
            }
        }

        for (; j < n; j++)
        {
            sum += U_row[j] * x[j];
        }

        float diag = U_row[i];
        x[i] = (qhmath_abs_f(diag) > MATRIX_RDIV_SINGULAR_TOL) ? (y[i] - sum) / diag : 0.0f;
    }
}

int32_t qhblas_hvx_matrix_rdiv_af(
    float *restrict input_matrix_a,
    float *restrict input_matrix_b,
    float *restrict output_matrix,
    float *restrict scratch,
    int32_t *restrict piv_scratch,
    uint32_t m,
    uint32_t n)
{
    if ((input_matrix_a == NULL) || (input_matrix_b == NULL) || (output_matrix == NULL)
        || (scratch == NULL) || (piv_scratch == NULL) || (m == 0) || (n == 0))
    {
        return -1;
    }

    float *LU = scratch;
    float *Binv = LU + (size_t)n * n;
    float *e_col = Binv + (size_t)n * n;
    float *b_perm = e_col + n;
    float *y = b_perm + n;
    float *x_col = y + n;

    for (uint32_t i = 0; i < n * n; i++)
    {
        LU[i] = input_matrix_b[i];
    }

    hvx_lu_decompose_scalar(LU, piv_scratch, n);

    for (uint32_t col = 0; col < n; col++)
    {
        for (uint32_t i = 0; i < n; i++)
        {
            e_col[i] = (i == col) ? 1.0f : 0.0f;
        }

        /* Apply permutation: irregular/data-dependent indexing, kept scalar. */
        for (uint32_t i = 0; i < n; i++)
        {
            b_perm[i] = e_col[piv_scratch[i]];
        }

        hvx_forward_substitute_row(LU, b_perm, y, n);
        hvx_backward_substitute_row(LU, y, x_col, n);

        /* Store x_col as column `col` of Binv: strided write, kept scalar. */
        for (uint32_t row = 0; row < n; row++)
        {
            Binv[row * n + col] = x_col[row];
        }
    }

    int32_t stride = VLEN / (int32_t)sizeof(float);
    uint32_t vec_iters = n / (uint32_t)stride;
    HVX_Vector zero_v = Q6_V_vzero();

    for (uint32_t i = 0; i < m; i++)
    {
        const float *a_row = input_matrix_a + (size_t)i * n;
        float *x_row = output_matrix + (size_t)i * n;

        for (uint32_t j = 0; j < n; j++)
        {
            HVX_Vector acc_qf = Q6_Vqf32_vadd_VsfVsf(zero_v, zero_v);

            uint32_t k = 0;
            for (; k < vec_iters * (uint32_t)stride; k += (uint32_t)stride)
            {
                HVX_Vector va = *(const HVX_UVector *)(a_row + k);

                /* Gather column j of Binv: strided read, no HVX gather
                 * instruction exists, kept as a scalar-to-buffer loop. */
                float __attribute__((aligned(VLEN))) b_col[32];
                for (int32_t kk = 0; kk < stride; kk++)
                {
                    b_col[kk] = Binv[(k + (uint32_t)kk) * n + j];
                }
                HVX_Vector vb = *(HVX_Vector *)b_col;

                HVX_Vector va_qf = Q6_Vqf32_vadd_VsfVsf(va, zero_v);
                HVX_Vector vb_qf = Q6_Vqf32_vadd_VsfVsf(vb, zero_v);
                acc_qf = Q6_Vqf32_vadd_Vqf32Vqf32(acc_qf, Q6_Vqf32_vmpy_Vqf32Vqf32(va_qf, vb_qf));
            }

            float __attribute__((aligned(VLEN))) acc_arr[32];
            *(HVX_Vector *)acc_arr = Q6_Vsf_equals_Vqf32(acc_qf);

            float sum = 0.0f;
            for (int32_t kk = 0; kk < stride; kk++)
            {
                sum += acc_arr[kk];
            }

            for (; k < n; k++)
            {
                sum += a_row[k] * Binv[k * n + j];
            }

            x_row[j] = sum;
        }
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
