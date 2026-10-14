/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_dilate7x7_ab.cpp

@brief
    Accuracy test for qhdsp_hvx_dilate7x7_ab (vector) function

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

static void qhdsp_hvx_dilate7x7_ab_ref(
    uint8_t *input,
    int32_t stride_i,
    uint32_t width,
    uint32_t height,
    uint8_t *output,
    int32_t stride_o)
{
    if ((input == NULL)
        || (output == NULL)
        || (height < 7)
        || ((uint32_t) input & 127)
        || ((uint32_t) output & 127)
        || (stride_i & 127)
        || (width & 127)
        || (stride_o & 127))
    {
        return;
    }
    for (int32_t i = 3; i < height-3; ++i)
    {
        for (int32_t j = 3; j < width-3; ++j)
        {
            uint8_t max = 0;
            for (int32_t k = 0; k < 7; ++k)
            {
                for (int32_t n = 0; n < 7; ++n)
                {
                    uint8_t pixel = input[(i-3+k)*stride_i + (j-3+n)];
                    if (max < pixel)
                    {
                        max = pixel;
                    }
                }
            }
            output[i*stride_o + j] = max;
        }
    }
}

static int run_dilate7x7_ab()
{
    int32_t width, height, stride;
    FILE* fp;
    printf("Test for qhdsp_hvx_dilate7x7_ab function:\n");
    width = 1920;
    height = 1080;
    stride = (width + VLEN-1) & (-VLEN);

    uint8_t *input = (uint8_t*)memalign(VLEN, stride*height*sizeof(uint8_t));
    uint8_t *output = (uint8_t*)memalign(VLEN, stride*height*sizeof(uint8_t));
    uint8_t *output_ref = (uint8_t*)memalign(VLEN, stride*height*sizeof(uint8_t));
    if (input == NULL || output == NULL || output_ref == NULL)
    {
        printf("Error: Could not allocate Memory for image\n");
        return 1;
    }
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
            printf("Error: Unable to read .bin from file\n");
            fclose(fp);
            goto err;
        }
    }
    fclose(fp);

    qhdsp_hvx_dilate7x7_ab(input, stride, width, height, output, stride);
    qhdsp_hvx_dilate7x7_ab_ref(input, stride, width, height, output_ref, stride);

    for (int32_t i = 3; i < height-3; ++i)
    {
        for (int32_t j = 3; j < width-3; ++j)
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

TEST(Dilate7x7_AB, Accuracy)
{
    ASSERT_EQ(0, run_dilate7x7_ab());
}

// Minimal GTest runner
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No scalar kernel supported for qhl_dilate7x7_ab\n";
    return 0; }
#endif // RUN_ON_HVX == 1
