/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_median3x3_ab.cpp

@brief
    Accuracy test for qhdsp_hvx_median3x3_ab (vector) function

=============================================================================**/
#include <iostream>
#include <gtest/gtest.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <stdint.h>
#if RUN_ON_HVX == 1
#include <hexagon_cache.h>
extern "C" {
#include "qhl_common.h"
#include "qhdsp_hvx.h"
}

#define VLEN 128

// --- Reference and helpers copied from the original C test ---
static int comparator(const void *va, const void *vb)
{
    uint8_t a = *(uint8_t *) va;
    uint8_t b = *(uint8_t *) vb;
    return a - b;
}

static void qhdsp_hvx_median3x3_ab_ref(
    uint8_t *input,
    int32_t stride_i,
    uint32_t width,
    uint32_t height,
    uint8_t *output,
    int32_t stride_o)
{
    if ((input == NULL)
        || (output == NULL)
        || (height < 3)
        || ((uint32_t) input & 127)
        || ((uint32_t) output & 127)
        || (stride_i & 127)
        || (width & 127)
        || (stride_o & 127))
    {
        return;
    }
    for (int32_t i = 1; i < (int32_t)height-1; ++i)
    {
        for (int32_t j = 1; j < (int32_t)width-1; ++j)
        {
            uint8_t pixels[9];
            for (int32_t k = 0; k < 3; ++k)
            {
                for (int32_t n = 0; n < 3; ++n)
                {
                    pixels[k*3+n] = input[(i-1+k)*stride_i + (j-1+n)];
                }
            }
            qsort(pixels, 9, sizeof(uint8_t), comparator);
            output[i*stride_o + j] = pixels[4];
        }
    }
}

static int run_median3x3_ab()
{
    int32_t width, height, stride;
    FILE* fp;
    printf("Test for qhdsp_hvx_median3x3_ab function:\n");
    // Parameters (kept as in original test)
    width = 1920;
    height = 1080;
    stride = (width + VLEN-1) & (-VLEN); // make stride a multiple of HVX vector size

    // Allocate memory (128B aligned)
    uint8_t *input      = (uint8_t*)memalign(VLEN, stride*height*sizeof(uint8_t));
    uint8_t *output     = (uint8_t*)memalign(VLEN, stride*height*sizeof(uint8_t));
    uint8_t *output_ref = (uint8_t*)memalign(VLEN, stride*height*sizeof(uint8_t));
    if (input == NULL || output == NULL || output_ref == NULL)
    {
        printf("Error: Could not allocate Memory for image\n");
        return 1;
    }

    // Read image input from file
#ifndef SIM_RUN
    fp = fopen("/vendor/qhl_hvx/qhdsp_hvx/image_processing/test_data/football1920x1080.bin", "rb");
    if (!fp) {
        fp = fopen("/usr/qhl_hvx/qhdsp_hvx/image_processing/test_data/football1920x1080.bin", "rb");
    }
#else
    fp = fopen("../../tests/qhdsp/image_processing/test_data/football1920x1080.bin", "rb");
#endif
    if (!fp)
    {
        printf("Error: Cannot open .bin file for input\n");
        goto err;
    }
    for (int32_t i = 0; i < height; ++i)
    {
        if(fread(&input[i*stride], sizeof(int8_t), sizeof(uint8_t)*width, fp) != width)
        {
            printf("Error: Unable to read from .bin file\n");
            fclose(fp);
            goto err;
        }
    }
    fclose(fp);

    // Call test functions
    qhdsp_hvx_median3x3_ab(input, stride, width, height, output, stride);
    qhdsp_hvx_median3x3_ab_ref(input, stride, width, height, output_ref, stride);

    for (int32_t i = 1; i < height-1; ++i)
    {
        for (int32_t j = 1; j < width-1; ++j)
        {
            if (output[i*stride + j] != output_ref[i*stride + j])
            {
                printf("Error on %ld %ld:\t got = %d \n OK = %d \n image size = %lu %lu\n",
                    (long)i, (long)j, output[i*stride + j], output_ref[i*stride + j], (unsigned long)width, (unsigned long)height);
                goto err;
            }
        }
    }
    printf("PASSED\n");
    free(input); free(output); free(output_ref);
    return 0;
err:
    free(input); free(output); free(output_ref);
    return 1;
}

// One single GoogleTest that covers the full run
TEST(Median3x3_AB, Accuracy)
{
    ASSERT_EQ(0, run_median3x3_ab());
}

// Provide main() in this file (no need for -lgtest_main)
int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No scalar kernel supported for qhl_median3x3_ab\n";
    return 0; }
#endif // RUN_ON_HVX == 1
