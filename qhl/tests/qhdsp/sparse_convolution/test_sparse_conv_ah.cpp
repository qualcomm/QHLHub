/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_sparse_conv_scatter_ah.cpp

@brief
    Accuracy test for qhdsp_hvx_sparse_conv_scatter_ah (vector) function

=============================================================================**/
#include <iostream>
#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdint.h>
#if RUN_ON_HVX == 1
#include "qhdsp_hvx.h"

#define VLEN          128
#define IND_SZ        256
#define KERN_SZ       77
#define WIDTH         20
#define HEIGHT        20
#define LOOPS         3
#define SCRATCHPAD_SZ (512 * 4)

static uint16_t in_indices[IND_SZ * 2]    __attribute__((aligned(VLEN)));
static int16_t  in_values[IND_SZ]         __attribute__((aligned(VLEN)));
static int16_t  kernel[KERN_SZ * KERN_SZ] __attribute__((aligned(VLEN)));
static int32_t  out_vals[IND_SZ]          __attribute__((aligned(VLEN)));
static int32_t  ref_vals[IND_SZ];
static uint8_t  scratchpad[SCRATCHPAD_SZ] __attribute__((aligned(VLEN)));

static void fill_random_input(uint16_t *in_indices, int16_t *in_values,
                               int16_t *kernel)
{
    for (uint32_t i = 0; i < IND_SZ * 2; i += 2) {
        in_indices[i]     = (uint16_t)(rand() % WIDTH);
        in_indices[i + 1] = (uint16_t)(rand() % HEIGHT);
    }
    for (uint32_t i = 0; i < IND_SZ; i++)
        in_values[i] = (int16_t)(rand() % 65534);
    for (uint32_t i = 0; i < KERN_SZ * KERN_SZ; i++)
        kernel[i] = (int16_t)(rand() % 65534);
}

static void generate_ref_output(const uint16_t *in_indices, const int16_t *in_values,
                                  const int16_t *kernel, int32_t *out_vals)
{
    const int half = KERN_SZ / 2;
    memset(out_vals, 0, IND_SZ * sizeof(int32_t));
    for (uint32_t i = 0; i < IND_SZ; i++) {
        int ox = in_indices[2 * i];
        int oy = in_indices[2 * i + 1];
        int32_t sum = 0;
        for (uint32_t j = 0; j < IND_SZ; j++) {
            int ix = in_indices[2 * j];
            int iy = in_indices[2 * j + 1];
            int n = ox - ix + half;
            int m = oy - iy + half;
            if (n >= 0 && n < KERN_SZ && m >= 0 && m < KERN_SZ)
                sum += (int32_t)in_values[j] * (int32_t)kernel[m * KERN_SZ + n];
        }
        out_vals[i] = sum;
    }
}

TEST(SparseConv_AH, InvalidInputs)
{
    memset(in_indices, 0, sizeof(in_indices));
    memset(in_values,  0, sizeof(in_values));
    memset(kernel,     0, sizeof(kernel));
    memset(out_vals,   0, sizeof(out_vals));
    memset(scratchpad, 0, sizeof(scratchpad));

    EXPECT_EQ(qhdsp_hvx_sparse_conv_scatter_ah(NULL,       IND_SZ, in_values, WIDTH, HEIGHT, kernel, KERN_SZ, scratchpad, SCRATCHPAD_SZ), -1);
    EXPECT_EQ(qhdsp_hvx_sparse_conv_scatter_ah(in_indices, 0,      in_values, WIDTH, HEIGHT, kernel, KERN_SZ, scratchpad, SCRATCHPAD_SZ), -1);
    EXPECT_EQ(qhdsp_hvx_sparse_conv_scatter_ah(in_indices, IND_SZ, NULL,      WIDTH, HEIGHT, kernel, KERN_SZ, scratchpad, SCRATCHPAD_SZ), -1);
    EXPECT_EQ(qhdsp_hvx_sparse_conv_scatter_ah(in_indices, IND_SZ, in_values, 0,     HEIGHT, kernel, KERN_SZ, scratchpad, SCRATCHPAD_SZ), -1);
    EXPECT_EQ(qhdsp_hvx_sparse_conv_scatter_ah(in_indices, IND_SZ, in_values, WIDTH, 0,      kernel, KERN_SZ, scratchpad, SCRATCHPAD_SZ), -1);
    EXPECT_EQ(qhdsp_hvx_sparse_conv_scatter_ah(in_indices, IND_SZ, in_values, WIDTH, HEIGHT, NULL,   KERN_SZ, scratchpad, SCRATCHPAD_SZ), -1);
    EXPECT_EQ(qhdsp_hvx_sparse_conv_scatter_ah(in_indices, IND_SZ, in_values, WIDTH, HEIGHT, kernel, 0,       scratchpad, SCRATCHPAD_SZ), -1);
    EXPECT_EQ(qhdsp_hvx_sparse_conv_scatter_ah(in_indices, IND_SZ, in_values, WIDTH, HEIGHT, kernel, KERN_SZ, NULL,       SCRATCHPAD_SZ), -1);
    EXPECT_EQ(qhdsp_hvx_sparse_conv_scatter_ah(in_indices, IND_SZ, in_values, WIDTH, HEIGHT, kernel, KERN_SZ, scratchpad, 0),             -1);

    EXPECT_EQ(qhdsp_hvx_sparse_conv_gather_ah(NULL,       IND_SZ, WIDTH, KERN_SZ, out_vals, scratchpad, SCRATCHPAD_SZ), -1);
    EXPECT_EQ(qhdsp_hvx_sparse_conv_gather_ah(in_indices, 0,      WIDTH, KERN_SZ, out_vals, scratchpad, SCRATCHPAD_SZ), -1);
    EXPECT_EQ(qhdsp_hvx_sparse_conv_gather_ah(in_indices, IND_SZ, 0,     KERN_SZ, out_vals, scratchpad, SCRATCHPAD_SZ), -1);
    EXPECT_EQ(qhdsp_hvx_sparse_conv_gather_ah(in_indices, IND_SZ, WIDTH, KERN_SZ, NULL,     scratchpad, SCRATCHPAD_SZ), -1);
    EXPECT_EQ(qhdsp_hvx_sparse_conv_gather_ah(in_indices, IND_SZ, WIDTH, KERN_SZ, out_vals, NULL,       SCRATCHPAD_SZ), -1);
    EXPECT_EQ(qhdsp_hvx_sparse_conv_gather_ah(in_indices, IND_SZ, WIDTH, KERN_SZ, out_vals, scratchpad, 0),             -1);
}

TEST(SparseConv_AH, ValidInputs)
{
    for (int loop = 0; loop < LOOPS; loop++) {
        memset(scratchpad, 0, SCRATCHPAD_SZ);

        fill_random_input(in_indices, in_values, kernel);
        generate_ref_output(in_indices, in_values, kernel, ref_vals);

        int32_t ret = qhdsp_hvx_sparse_conv_ah(in_indices, IND_SZ, in_values,
                                                WIDTH, HEIGHT, kernel, KERN_SZ,
                                                out_vals, scratchpad, SCRATCHPAD_SZ);
        ASSERT_EQ(ret, 0);

        for (uint32_t j = 0; j < IND_SZ; j++) {
            EXPECT_EQ(ref_vals[j], out_vals[j])
                << "mismatch at j=" << j << " loop=" << loop;
            if (ref_vals[j] != out_vals[j]) break;
        }
    }
}

int main(int argc, char **argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No scalar kernel supported for qhl_sparse_conv_ah\n";
    return 0; }
#endif // RUN_ON_HVX == 1
