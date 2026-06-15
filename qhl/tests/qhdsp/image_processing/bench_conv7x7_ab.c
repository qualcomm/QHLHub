#if RUN_ON_HVX == 1
/**=============================================================================
@file
    bench_conv7x7_ab.c

@brief
    Benchmark for measuring performance of qhdsp_hvx_conv7x7_ab function.
    Macro-free version — reports CPC/CPM/USPC/USPM.

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <hexagon_cache.h>
#include "qhl_common.h"
#include "qhdsp_hvx.h"

//#define NR_OF_ITERATIONS 10000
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

int main(int argc, char* argv[])
{
    int32_t width, height, stride;
    double cpc, cpm, uspc, uspm;
    FILE* fp;

    printf("Benchmark for qhdsp_hvx_conv7x7_ab function:\n");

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
    if((fp = fopen("/vendor/qhl_hvx/qhdsp_hvx/image_processing/test_data/football1920x1080.bin", "rb")) < 0)
#else
    if((fp = fopen("../../tests/qhdsp/image_processing/test_data/football1920x1080.bin", "rb")) < 0)
#endif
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
            qhdsp_hvx_conv7x7_ab(input, stride, width, height, mask, 4, output, stride);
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
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
