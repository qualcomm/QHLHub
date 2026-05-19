/**=============================================================================
@file
    bench_conv7x7_ab.c

@brief
    Benchmark for measuring performance of qhdsp_hvx_conv7x7_ab function.

Copyright (c) 2020 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <hexagon_cache.h>
#include "qhl_common.h"
#include "qhdsp_hvx.h"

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

    /* -----------------------------------------------------*/
    /*  Get input parameters                                */
    /* -----------------------------------------------------*/
    width  = 1920;
    height = 1080;
    stride = (width + VLEN-1) & (-VLEN);  // make stride a multiple of HVX vector size

    /* -----------------------------------------------------*/
    /*  Allocate memory for input/output                    */
    /* -----------------------------------------------------*/
    uint8_t *input  = memalign(VLEN, stride*height*sizeof(uint8_t));
    uint8_t *output = memalign(VLEN, stride*height*sizeof(uint8_t));

    if (input == NULL || output == NULL)
    {
        printf("Error: Could not allocate Memory for image\n");
        return 1;
    }

    /* -----------------------------------------------------*/
    /*  Read image input from file                          */
    /* -----------------------------------------------------*/
#ifndef SIM_RUN
    if((fp = fopen("/vendor/qhl_hvx/qhdsp_hvx/image_processing/test_data/football1920x1080.bin", "rb")) < 0)
#else
	if((fp = fopen("../vector/tests/qhdsp_hvx/image_processing/test_data/football1920x1080.bin", "rb")) < 0)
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

    /* -----------------------------------------------------*/
    /*  Call benchmark fuction                              */
    /* -----------------------------------------------------*/
    cpc = 0;
    uspc = 0;
    for (int32_t i = 0; i < NR_OF_ITERATIONS; ++i)
    {
        hexagon_buffer_cleaninv(input, stride*height*sizeof(uint8_t));
        measurement_start();
        qhdsp_hvx_conv7x7_ab(input, stride, width, height, mask, 4, output, stride);
        measurement_finish();
        cpc += measurement_get_cycles();
        uspc += measurement_get_us();
    }

    cpc /= (double) NR_OF_ITERATIONS;
    uspc /= (double) NR_OF_ITERATIONS;
    cpm = cpc / (double) (width * height);
    uspm = uspc / (double) (width * height);
    printf("  %11.4f CPC %11.4f MPS | %11.4f CPM %11.4f MPSPM | image size = %lu %lu\n",
           cpc, 1.0 / uspc, cpm, 1.0 / uspm, width, height);
    free(input);
    free(output);

    return 0;

err:
    free(input);
    free(output);

    return 1;
}
