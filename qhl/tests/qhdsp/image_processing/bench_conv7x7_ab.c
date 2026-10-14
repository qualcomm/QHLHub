/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_conv7x7_ab.c

@brief
    Benchmark for measuring performance of qhdsp_hvx_conv7x7_ab function.
    Macro-free version — reports CPC/CPM/USPC/USPM.

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <hexagon_cache.h>
#include "qhl_common.h"

#if (RUN_ON_HVX == 1)
    #include "qhdsp_hvx.h"
#endif

#define VLEN 128

static int8_t mask[49] =
{
    1, 1, 1,  -7, 1, 1, 1,
    2, 2, 2,  -8, 2, 2, 2,
    3, 3, 3,  -9, 3, 3, 3,
    4, 4, 4, -10, 4, 4, 4,
    1, 1, 1, -11, 1, 1, 1,
    2, 2, 2, -12, 2, 2, 2,
    3, 3, 3, -13, 3, 3, 3
};

static int32_t qhl_conv7x7_ab(uint8_t *input, int32_t stride_i, uint32_t width, uint32_t height, int8_t *mask, uint32_t shift, uint8_t *output, int32_t stride_o)
{
    #if (RUN_ON_HVX == 1)
        return qhdsp_hvx_conv7x7_ab(input, stride_i, width, height, mask, shift, output, stride_o);
    #else
        return 0;
    #endif
}

int main(int argc, char* argv[])
{
    #if(RUN_ON_HVX != 1)
        printf("Not supported for scalar\n");
        return 0;
    #endif

    int32_t width, height, stride;
    double cpc, cpm, uspc, uspm;
    FILE* fp;

    printf("Benchmark for qhl_conv7x7_ab function:\n");

    width  = 1920;
    height = 1080;
    stride = (width + VLEN-1) & (-VLEN);

    uint8_t *input  = memalign(VLEN, stride*height*sizeof(uint8_t));
    uint8_t *output = memalign(VLEN, stride*height*sizeof(uint8_t));

    if (input == NULL || output == NULL)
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
            printf("Error: Unable to read from .bin file\n");
            fclose(fp);
            goto err;
        }
    }
    fclose(fp);

    {
        double total_cycles = 0.0, total_us = 0.0;
        for (int32_t i = 0; i < NR_OF_ITERATIONS; ++i)
        {
            //hexagon_buffer_cleaninv(input, stride*height*sizeof(uint8_t));
            measurement_start();
            qhl_conv7x7_ab(input, stride, width, height, mask, 4, output, stride);
            measurement_finish();
            total_cycles += measurement_get_cycles();
            total_us     += measurement_get_us();
        }

        cpc  = total_cycles / (double)NR_OF_ITERATIONS;
        uspc = total_us     / (double)NR_OF_ITERATIONS;
        cpm  = cpc  / (double)(width * height);
        uspm = uspc / (double)(width * height);

        printf("Benchmark: bench_conv7x7_ab\n");
        printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
        printf("  CPM  (cycles/element) : %10.4f\n", cpm);
        printf("  USPC (us/call)        : %10.6f\n", uspc);
        printf("  USPM (us/element)     : %10.6f\n", uspm);
    }

    free(input);
    free(output);
    return 0;

err:
    free(input);
    free(output);
    return 1;
}
