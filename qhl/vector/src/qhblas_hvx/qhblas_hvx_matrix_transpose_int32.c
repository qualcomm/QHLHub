/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    qhblas_hvx_matrix_transpose_int32.c

@brief
    HVX functions that calculate the transpose of a 32-bit integer matrix,
    both out-of-place (rectangular) and in-place (square), using a genuine
    HVX shuffle-network butterfly transpose of 32x32 tiles.

    Function prototypes
        int32_t qhblas_hvx_matrix_transpose_int32_outofplace(int32_t *input_matrix,
                                                              int32_t *output_matrix,
                                                              uint32_t m,
                                                              uint32_t n);
        int32_t qhblas_hvx_matrix_transpose_int32_inplace(int32_t *matrix,
                                                           uint32_t n);

=============================================================================**/

#if __HVX_ARCH__ >= 68

#include <stddef.h>
#include "hvx_internal.h"

typedef union
{
    HVX_VectorPair VV;
    struct
    {
        HVX_Vector l;
        HVX_Vector h;
    } V;
} HVX_VP32;

#define VS1_0 VS1__0.VV
#define VS3_2 VS3__2.VV
#define VS5_4 VS5__4.VV
#define VS7_6 VS7__6.VV
#define VS9_8 VS9__8.VV
#define VS11_10 VS11__10.VV
#define VS13_12 VS13__12.VV
#define VS15_14 VS15__14.VV
#define VS17_16 VS17__16.VV
#define VS19_18 VS19__18.VV
#define VS21_20 VS21__20.VV
#define VS23_22 VS23__22.VV
#define VS25_24 VS25__24.VV
#define VS27_26 VS27__26.VV
#define VS29_28 VS29__28.VV
#define VS31_30 VS31__30.VV

#define VS0 VS1__0.V.l
#define VS1 VS1__0.V.h
#define VS2 VS3__2.V.l
#define VS3 VS3__2.V.h
#define VS4 VS5__4.V.l
#define VS5 VS5__4.V.h
#define VS6 VS7__6.V.l
#define VS7 VS7__6.V.h
#define VS8 VS9__8.V.l
#define VS9 VS9__8.V.h
#define VS10 VS11__10.V.l
#define VS11 VS11__10.V.h
#define VS12 VS13__12.V.l
#define VS13 VS13__12.V.h
#define VS14 VS15__14.V.l
#define VS15 VS15__14.V.h
#define VS16 VS17__16.V.l
#define VS17 VS17__16.V.h
#define VS18 VS19__18.V.l
#define VS19 VS19__18.V.h
#define VS20 VS21__20.V.l
#define VS21 VS21__20.V.h
#define VS22 VS23__22.V.l
#define VS23 VS23__22.V.h
#define VS24 VS25__24.V.l
#define VS25 VS25__24.V.h
#define VS26 VS27__26.V.l
#define VS27 VS27__26.V.h
#define VS28 VS29__28.V.l
#define VS29 VS29__28.V.h
#define VS30 VS31__30.V.l
#define VS31 VS31__30.V.h

#define VD1_0 VD1__0.VV
#define VD3_2 VD3__2.VV
#define VD5_4 VD5__4.VV
#define VD7_6 VD7__6.VV
#define VD9_8 VD9__8.VV
#define VD11_10 VD11__10.VV
#define VD13_12 VD13__12.VV
#define VD15_14 VD15__14.VV
#define VD17_16 VD17__16.VV
#define VD19_18 VD19__18.VV
#define VD21_20 VD21__20.VV
#define VD23_22 VD23__22.VV
#define VD25_24 VD25__24.VV
#define VD27_26 VD27__26.VV
#define VD29_28 VD29__28.VV
#define VD31_30 VD31__30.VV

#define VD0 VD1__0.V.l
#define VD1 VD1__0.V.h
#define VD2 VD3__2.V.l
#define VD3 VD3__2.V.h
#define VD4 VD5__4.V.l
#define VD5 VD5__4.V.h
#define VD6 VD7__6.V.l
#define VD7 VD7__6.V.h
#define VD8 VD9__8.V.l
#define VD9 VD9__8.V.h
#define VD10 VD11__10.V.l
#define VD11 VD11__10.V.h
#define VD12 VD13__12.V.l
#define VD13 VD13__12.V.h
#define VD14 VD15__14.V.l
#define VD15 VD15__14.V.h
#define VD16 VD17__16.V.l
#define VD17 VD17__16.V.h
#define VD18 VD19__18.V.l
#define VD19 VD19__18.V.h
#define VD20 VD21__20.V.l
#define VD21 VD21__20.V.h
#define VD22 VD23__22.V.l
#define VD23 VD23__22.V.h
#define VD24 VD25__24.V.l
#define VD25 VD25__24.V.h
#define VD26 VD27__26.V.l
#define VD27 VD27__26.V.h
#define VD28 VD29__28.V.l
#define VD29 VD29__28.V.h
#define VD30 VD31__30.V.l
#define VD31 VD31__30.V.h

#define DECLARE_HVX_REGISTERS_I32 \
        HVX_VP32 VS1__0, VS3__2, VS5__4, VS7__6, VS9__8, VS11__10, VS13__12, VS15__14; \
        HVX_VP32 VS17__16, VS19__18, VS21__20, VS23__22, VS25__24, VS27__26, VS29__28, VS31__30; \
        HVX_VP32 VD1__0, VD3__2, VD5__4, VD7__6, VD9__8, VD11__10, VD13__12, VD15__14; \
        HVX_VP32 VD17__16, VD19__18, VD21__20, VD23__22, VD25__24, VD27__26, VD29__28, VD31__30;

#define FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover, vDst) \
        if (leftover > 0) {\
        vSrc = (HVX_Vector*)(in);\
        vec1 = *(HVX_Vector*)(vSrc++); \
        vec2 = *(HVX_Vector*)(vSrc); \
        vDst = Q6_V_valign_VVR(vec2, vec1, (size_t)(in)); \
        }\

#define WRITE_RES_I32(VD, col_leftover, row_leftover, out) \
        if (col_leftover > 0) {\
            vstu_variable(out, row_leftover*4, VD); \
        }

/* Transposes a 32x32 tile of 32-bit integers via a 5-stage HVX shuffle
 * butterfly network (same technique as qhblas_hvx_matrix_transpose_aqf32,
 * applicable unchanged since int32 lanes match the 32-bit qf32 lane width). */
static void transpose32X32_int32(int32_t *in, int32_t *out, uint32_t m, uint32_t n,
                                  int32_t col_leftover, int32_t row_leftover)
{
    DECLARE_HVX_REGISTERS_I32;
    HVX_Vector *vSrc;
    HVX_Vector vec1, vec2;
    int32_t leftover = row_leftover;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS0); in += n;  FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS1); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS2); in += n;  FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS3); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS4); in += n;  FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS5); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS6); in += n;  FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS7); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS8); in += n;  FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS9); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS10); in += n; FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS11); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS12); in += n; FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS13); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS14); in += n; FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS15); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS16); in += n; FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS17); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS18); in += n; FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS19); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS20); in += n; FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS21); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS22); in += n; FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS23); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS24); in += n; FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS25); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS26); in += n; FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS27); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS28); in += n; FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS29); in += n;
    FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS30); in += n; FILL_VECTOR_I32(in, vSrc, vec1, vec2, leftover--, VS31); in += n;

    /* Shuffle the 32-bit lanes. */
    VD1_0 = Q6_W_vshuff_VVR(VS1, VS0, -4);      VD3_2 = Q6_W_vshuff_VVR(VS3, VS2, -4);
    VD5_4 = Q6_W_vshuff_VVR(VS5, VS4, -4);      VD7_6 = Q6_W_vshuff_VVR(VS7, VS6, -4);
    VD9_8 = Q6_W_vshuff_VVR(VS9, VS8, -4);      VD11_10 = Q6_W_vshuff_VVR(VS11, VS10, -4);
    VD13_12 = Q6_W_vshuff_VVR(VS13, VS12, -4);  VD15_14 = Q6_W_vshuff_VVR(VS15, VS14, -4);
    VD17_16 = Q6_W_vshuff_VVR(VS17, VS16, -4);  VD19_18 = Q6_W_vshuff_VVR(VS19, VS18, -4);
    VD21_20 = Q6_W_vshuff_VVR(VS21, VS20, -4);  VD23_22 = Q6_W_vshuff_VVR(VS23, VS22, -4);
    VD25_24 = Q6_W_vshuff_VVR(VS25, VS24, -4);  VD27_26 = Q6_W_vshuff_VVR(VS27, VS26, -4);
    VD29_28 = Q6_W_vshuff_VVR(VS29, VS28, -4);  VD31_30 = Q6_W_vshuff_VVR(VS31, VS30, -4);

    /* Shuffle the 64-bit lanes. */
    VS1_0 = Q6_W_vshuff_VVR(VD2, VD0, -8);      VS3_2 = Q6_W_vshuff_VVR(VD3, VD1, -8);
    VS5_4 = Q6_W_vshuff_VVR(VD6, VD4, -8);      VS7_6 = Q6_W_vshuff_VVR(VD7, VD5, -8);
    VS9_8 = Q6_W_vshuff_VVR(VD10, VD8, -8);     VS11_10 = Q6_W_vshuff_VVR(VD11, VD9, -8);
    VS13_12 = Q6_W_vshuff_VVR(VD14, VD12, -8);  VS15_14 = Q6_W_vshuff_VVR(VD15, VD13, -8);
    VS17_16 = Q6_W_vshuff_VVR(VD18, VD16, -8);  VS19_18 = Q6_W_vshuff_VVR(VD19, VD17, -8);
    VS21_20 = Q6_W_vshuff_VVR(VD22, VD20, -8);  VS23_22 = Q6_W_vshuff_VVR(VD23, VD21, -8);
    VS25_24 = Q6_W_vshuff_VVR(VD26, VD24, -8);  VS27_26 = Q6_W_vshuff_VVR(VD27, VD25, -8);
    VS29_28 = Q6_W_vshuff_VVR(VD30, VD28, -8);  VS31_30 = Q6_W_vshuff_VVR(VD31, VD29, -8);

    /* Shuffle the 128-bit lanes. */
    VD1_0 = Q6_W_vshuff_VVR(VS4, VS0, -16);      VD3_2 = Q6_W_vshuff_VVR(VS5, VS1, -16);
    VD5_4 = Q6_W_vshuff_VVR(VS6, VS2, -16);      VD7_6 = Q6_W_vshuff_VVR(VS7, VS3, -16);
    VD9_8 = Q6_W_vshuff_VVR(VS12, VS8, -16);     VD11_10 = Q6_W_vshuff_VVR(VS13, VS9, -16);
    VD13_12 = Q6_W_vshuff_VVR(VS14, VS10, -16);  VD15_14 = Q6_W_vshuff_VVR(VS15, VS11, -16);
    VD17_16 = Q6_W_vshuff_VVR(VS20, VS16, -16);  VD19_18 = Q6_W_vshuff_VVR(VS21, VS17, -16);
    VD21_20 = Q6_W_vshuff_VVR(VS22, VS18, -16);  VD23_22 = Q6_W_vshuff_VVR(VS23, VS19, -16);
    VD25_24 = Q6_W_vshuff_VVR(VS28, VS24, -16);  VD27_26 = Q6_W_vshuff_VVR(VS29, VS25, -16);
    VD29_28 = Q6_W_vshuff_VVR(VS30, VS26, -16);  VD31_30 = Q6_W_vshuff_VVR(VS31, VS27, -16);

    /* Shuffle the 256-bit lanes. */
    VS1_0 = Q6_W_vshuff_VVR(VD8, VD0, -32);      VS3_2 = Q6_W_vshuff_VVR(VD9, VD1, -32);
    VS5_4 = Q6_W_vshuff_VVR(VD10, VD2, -32);     VS7_6 = Q6_W_vshuff_VVR(VD11, VD3, -32);
    VS9_8 = Q6_W_vshuff_VVR(VD12, VD4, -32);     VS11_10 = Q6_W_vshuff_VVR(VD13, VD5, -32);
    VS13_12 = Q6_W_vshuff_VVR(VD14, VD6, -32);   VS15_14 = Q6_W_vshuff_VVR(VD15, VD7, -32);
    VS17_16 = Q6_W_vshuff_VVR(VD24, VD16, -32);  VS19_18 = Q6_W_vshuff_VVR(VD25, VD17, -32);
    VS21_20 = Q6_W_vshuff_VVR(VD26, VD18, -32);  VS23_22 = Q6_W_vshuff_VVR(VD27, VD19, -32);
    VS25_24 = Q6_W_vshuff_VVR(VD28, VD20, -32);  VS27_26 = Q6_W_vshuff_VVR(VD29, VD21, -32);
    VS29_28 = Q6_W_vshuff_VVR(VD30, VD22, -32);  VS31_30 = Q6_W_vshuff_VVR(VD31, VD23, -32);

    /* Shuffle the 512-bit lanes. */
    VD1_0 = Q6_W_vshuff_VVR(VS16, VS0, -64);     VD3_2 = Q6_W_vshuff_VVR(VS17, VS1, -64);
    VD5_4 = Q6_W_vshuff_VVR(VS18, VS2, -64);     VD7_6 = Q6_W_vshuff_VVR(VS19, VS3, -64);
    VD9_8 = Q6_W_vshuff_VVR(VS20, VS4, -64);     VD11_10 = Q6_W_vshuff_VVR(VS21, VS5, -64);
    VD13_12 = Q6_W_vshuff_VVR(VS22, VS6, -64);   VD15_14 = Q6_W_vshuff_VVR(VS23, VS7, -64);
    VD17_16 = Q6_W_vshuff_VVR(VS24, VS8, -64);   VD19_18 = Q6_W_vshuff_VVR(VS25, VS9, -64);
    VD21_20 = Q6_W_vshuff_VVR(VS26, VS10, -64);  VD23_22 = Q6_W_vshuff_VVR(VS27, VS11, -64);
    VD25_24 = Q6_W_vshuff_VVR(VS28, VS12, -64);  VD27_26 = Q6_W_vshuff_VVR(VS29, VS13, -64);
    VD29_28 = Q6_W_vshuff_VVR(VS30, VS14, -64);  VD31_30 = Q6_W_vshuff_VVR(VS31, VS15, -64);

    WRITE_RES_I32(VD0, col_leftover--, row_leftover, out);     WRITE_RES_I32(VD1, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD2, col_leftover--, row_leftover, out += m);  WRITE_RES_I32(VD3, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD4, col_leftover--, row_leftover, out += m);  WRITE_RES_I32(VD5, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD6, col_leftover--, row_leftover, out += m);  WRITE_RES_I32(VD7, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD8, col_leftover--, row_leftover, out += m);  WRITE_RES_I32(VD9, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD10, col_leftover--, row_leftover, out += m); WRITE_RES_I32(VD11, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD12, col_leftover--, row_leftover, out += m); WRITE_RES_I32(VD13, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD14, col_leftover--, row_leftover, out += m); WRITE_RES_I32(VD15, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD16, col_leftover--, row_leftover, out += m); WRITE_RES_I32(VD17, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD18, col_leftover--, row_leftover, out += m); WRITE_RES_I32(VD19, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD20, col_leftover--, row_leftover, out += m); WRITE_RES_I32(VD21, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD22, col_leftover--, row_leftover, out += m); WRITE_RES_I32(VD23, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD24, col_leftover--, row_leftover, out += m); WRITE_RES_I32(VD25, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD26, col_leftover--, row_leftover, out += m); WRITE_RES_I32(VD27, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD28, col_leftover--, row_leftover, out += m); WRITE_RES_I32(VD29, col_leftover--, row_leftover, out += m);
    WRITE_RES_I32(VD30, col_leftover--, row_leftover, out += m); WRITE_RES_I32(VD31, col_leftover--, row_leftover, out += m);
}

int32_t qhblas_hvx_matrix_transpose_int32_outofplace(
    int32_t *restrict input_matrix,
    int32_t *restrict output_matrix,
    uint32_t m,
    uint32_t n)
{
    if (input_matrix == NULL || output_matrix == NULL || m == 0 || n == 0)
    {
        return -1;
    }

    uint32_t row_leftover = m & 31;
    uint32_t row_block_rundown = m / 32;

    uint32_t col_leftover = n & 31;
    uint32_t col_block_rundown = n / 32;

    for (uint32_t i = 0; i < row_block_rundown; i++)
    {
        int32_t *row_address = input_matrix + (i * 32 * n);

        for (uint32_t j = 0; j < col_block_rundown; j++)
        {
            l2fetch(row_address + 64, 128, 4 * n, 32, 0);

            int32_t *out = output_matrix + 32 * m * j + i * 32;
            transpose32X32_int32(row_address, out, m, n, 32, 32);

            row_address += 32;
        }

        if (col_leftover > 0)
        {
            int32_t *out = output_matrix + 32 * m * col_block_rundown + i * 32;
            transpose32X32_int32(row_address, out, m, n, col_leftover, 32);
        }
    }

    if (row_leftover > 0)
    {
        int32_t *row_address = input_matrix + (n * 32 * row_block_rundown);
        for (uint32_t j = 0; j < col_block_rundown; j++)
        {
            int32_t *out = output_matrix + 32 * m * j + row_block_rundown * 32;
            transpose32X32_int32(row_address, out, m, n, 32, row_leftover);
            row_address += 32;
        }

        if (col_leftover > 0)
        {
            int32_t *out = output_matrix + 32 * m * col_block_rundown + row_block_rundown * 32;
            transpose32X32_int32(row_address, out, m, n, col_leftover, row_leftover);
        }
    }

    return 0;
}

int32_t qhblas_hvx_matrix_transpose_int32_inplace(
    int32_t *restrict matrix,
    uint32_t n)
{
    if (matrix == NULL || n == 0)
    {
        return -1;
    }

    int32_t __attribute__((aligned(VLEN))) tile_buf[32 * 32];
    uint32_t tile_count = n / 32;
    uint32_t rem = n & 31;

    /* Transpose diagonal tiles via the shuffle network, staged through a
     * scratch buffer since source and destination overlap in-place. */
    for (uint32_t t = 0; t < tile_count; t++)
    {
        int32_t *tile = matrix + t * 32 * n + t * 32;
        transpose32X32_int32(tile, tile_buf, 32, n, 32, 32);

        for (uint32_t r = 0; r < 32; r++)
        {
            for (uint32_t c = 0; c < 32; c++)
            {
                tile[r * n + c] = tile_buf[r * 32 + c];
            }
        }
    }

    /* Swap and transpose off-diagonal tile pairs. */
    for (uint32_t tr = 0; tr < tile_count; tr++)
    {
        for (uint32_t tc = tr + 1; tc < tile_count; tc++)
        {
            int32_t *tile_upper = matrix + tr * 32 * n + tc * 32;
            int32_t *tile_lower = matrix + tc * 32 * n + tr * 32;

            int32_t __attribute__((aligned(VLEN))) buf_upper[32 * 32];
            int32_t __attribute__((aligned(VLEN))) buf_lower[32 * 32];

            transpose32X32_int32(tile_upper, buf_upper, 32, n, 32, 32);
            transpose32X32_int32(tile_lower, buf_lower, 32, n, 32, 32);

            for (uint32_t r = 0; r < 32; r++)
            {
                for (uint32_t c = 0; c < 32; c++)
                {
                    tile_upper[r * n + c] = buf_lower[r * 32 + c];
                    tile_lower[r * n + c] = buf_upper[r * 32 + c];
                }
            }
        }
    }

    /* Handle the remainder rows/cols with a scalar fallback. */
    if (rem > 0)
    {
        uint32_t full = tile_count * 32;
        for (uint32_t i = 0; i < full; i++)
        {
            for (uint32_t j = full; j < n; j++)
            {
                int32_t tmp = matrix[i * n + j];
                matrix[i * n + j] = matrix[j * n + i];
                matrix[j * n + i] = tmp;
            }
        }
        for (uint32_t i = full; i < n; i++)
        {
            for (uint32_t j = i + 1; j < n; j++)
            {
                int32_t tmp = matrix[i * n + j];
                matrix[i * n + j] = matrix[j * n + i];
                matrix[j * n + i] = tmp;
            }
        }
    }

    return 0;
}

#endif /* __HVX_ARCH__ >= 68 */
