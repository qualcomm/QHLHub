/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    test_conv5x5_ab.cpp

@brief
    Accuracy test for qhdsp_hvx_conv5x5_ab (vector) function

=============================================================================**/
#include <gtest/gtest.h>
#include <stdio.h>
#include <stdlib.h>
#if RUN_ON_HVX == 1
#include <hexagon_cache.h>
extern "C" {
#include "qhl_common.h"
#include "qhdsp_hvx.h"
}

#define VLEN 128
static void qhdsp_hvx_conv5x5_ab_ref(
    uint8_t *input,
    int32_t stride_i,
    uint32_t width,
    uint32_t height,
    int8_t *mask,
    uint32_t shift,
    uint8_t *output,
    int32_t stride_o)
{
    if ((input == NULL)
        || (mask == NULL)
        || (output == NULL)
        || (height < 5)
        || ((uint32_t) input & 127)
        || ((uint32_t) output & 127)
        || (stride_i & 127)
        || (width & 127)
        || (stride_o & 127))
    {
        return;
    }
    for (int32_t i = 2; i < height-2; ++i)
    {
        for (int32_t j = 2; j < width-2; ++j)
        {
            int32_t sum = 0;
            for (int32_t k = 0; k < 5; ++k)
            {
                for (int32_t n = 0; n < 5; ++n)
                {
                    int16_t pixel = input[(i-2+k)*stride_i + (j-2+n)];
                    int16_t maskv = mask[k*5+n];
                    sum += pixel * maskv;
                }
            }
            sum = sum >> shift;
            if (sum < 0) sum = 0;
            if (sum > 255) sum = 255;
            output[i*stride_o + j] = sum;
        }
    }
}
static int8_t mask[25] =
{
    1, 1, -4, 1, 1,
    2, 2, -5, 2, 2,
    3, 3, -6, 3, 3,
    4, 4, -7, 4, 4,
    5, 5, -8, 5, 5
};

static int run_conv5x5_ab()
{
    int32_t width, height, stride;
    FILE* fp;
    printf("Test for qhdsp_hvx_conv5x5_ab function:\n");
    /* ----------------------------------------------- */
    /* Get input parameters */
    /* ----------------------------------------------- */
    width = 1920;
    height = 1080;
    stride = (width + VLEN-1) & (-VLEN); // make stride a multiple of HVX vector size
    /* ----------------------------------------------- */
    /* Allocate memory for input/output */
    /* ----------------------------------------------- */
    uint8_t *input = (uint8_t*)memalign(VLEN, stride*height*sizeof(uint8_t));
    uint8_t *output = (uint8_t*)memalign(VLEN, stride*height*sizeof(uint8_t));
    uint8_t *output_ref = (uint8_t*)memalign(VLEN, stride*height*sizeof(uint8_t));
    if (input == NULL || output == NULL || output_ref == NULL)
    {
        printf("Error: Could not allocate Memory for image\n");
        return 1;
    }
    /* ----------------------------------------------- */
    /* Read image input from file */
    /* ----------------------------------------------- */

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
    /* ----------------------------------------------- */
    /* Call test fuctions */
    /* ----------------------------------------------- */
    qhdsp_hvx_conv5x5_ab(input, stride, width, height, mask, 4, output, stride);
    qhdsp_hvx_conv5x5_ab_ref(input, stride, width, height, mask, 4, output_ref, stride);
    for (int32_t i = 2; i < height-2; ++i)
    {
        for (int32_t j = 2; j < width-2; ++j)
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
    free(input);
    free(output);
    free(output_ref);
    return 0;
err:
    free(input);
    free(output);
    free(output_ref);
    return 1;
}

TEST(Conv5x5_AB, Accuracy)
{
    ASSERT_EQ(0, run_conv5x5_ab());
}

// Minimal GTest runner
int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
#else
int main() {
    std::cout<<"No scalar kernel supported for qhl_conv5x5_ab\n";
    return 0; }
#endif // RUN_ON_HVX == 1
