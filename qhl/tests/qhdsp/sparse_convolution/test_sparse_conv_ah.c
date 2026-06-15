#if RUN_ON_HVX == 1
/**=============================================================================
@file
    test_sparse_conv_ah.c

@brief
    Accuracy test for qhdsp_hvx_sparse_conv_scatter_ah and qhdsp_hvx_sparse_conv_gather_ah
    functions.

Copyright (c) 2022 Qualcomm Technologies Incorporated.
All Rights Reserved. Qualcomm Proprietary and Confidential.
=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <hexagon_cache.h>
#include "qhl_common.h"
#include "qhdsp_hvx.h"
#include "HAP_compute_res.h"

#define IND_SZ 256
#define KERN_SZ 77
#define WIDTH 20
#define HEIGHT 20
#define LOOPS 3

#define SCRATCHPAD_SZ (512*4)

#pragma weak HAP_compute_res_acquire
#pragma weak HAP_compute_res_release



void qhdsp_sparse_conv_ref(uint16_t* in_indices, int16_t* in_values, uint32_t in_size, int16_t* kernel,  uint32_t kernel_size, int width, int height, int32_t** out_values)
{
    uint32_t mappped_output_size = in_size * 2 * kernel_size * kernel_size;
    uint32_t *mapped_output_idxs = (uint32_t*) malloc(sizeof(uint32_t)* mappped_output_size);
    uint32_t *mappped_output_vals = (uint32_t *)malloc(sizeof(uint32_t) * in_size * kernel_size * kernel_size);
    uint16_t *sub_out_idx = (uint16_t*)malloc(sizeof(uint32_t) * in_size * 2);
    int32_t *sub_out_vals = (int32_t*)malloc(sizeof(int32_t)* in_size);

    uint32_t i, j, m, n;
    for(i = 0; i < mappped_output_size; i++) {
        mapped_output_idxs[i] = -1;
    }

    for(i = 0; i < in_size*2; i+=2) {
        int x = in_indices[i];
        int y = in_indices[i+1];

        int mappped_output_offset = (i * kernel_size * kernel_size);

        for(m = 0; m < kernel_size; m++) {
            int mappped_output_idx_y = y + (m - kernel_size/2);
            if(mappped_output_idx_y < 0 || mappped_output_idx_y >= height)
                continue;
            for(n = 0; n < kernel_size; n++) {
                int mappped_output_idx_x = x + (n - kernel_size/2);
                if(mappped_output_idx_x < 0 || mappped_output_idx_x >= width)
                    continue;
                mapped_output_idxs[mappped_output_offset + m * kernel_size*2 + n*2] = mappped_output_idx_x;
                mapped_output_idxs[mappped_output_offset + m * kernel_size*2 + n*2 + 1] = mappped_output_idx_y;
            }
        }
    }

    for(i = 0; i < in_size; i++) {
        int out_offset = i * kernel_size * kernel_size;
        for(m = 0; m < kernel_size; m++) {
            for(n = 0; n < kernel_size; n++) {
                mappped_output_vals[out_offset + m*kernel_size + n] = in_values[i] * kernel[m*kernel_size +n];
            }
        }
    }

    for(i = 0; i < in_size*2; i+=2) {
        int x = in_indices[i];
        int y = in_indices[i+1];
        int outval = 0;
        for(j = 0; j < mappped_output_size; j+=2) {
            int m = mapped_output_idxs[j];
            int n = mapped_output_idxs[j+1];
            if(x == m && y == n) {
                outval += mappped_output_vals[j/2];
            }
        }
        *sub_out_vals = outval; sub_out_vals++;
        *sub_out_idx = x; sub_out_idx++;
        *sub_out_idx = y; sub_out_idx++;
    }
    *out_values = sub_out_vals-in_size;
    free(mapped_output_idxs);
    free(mappped_output_vals);
}


void init_input_indices(uint16_t *input, uint32_t length, int16_t lo, int16_t hi)
{
    for (uint32_t i = 0; i < length; ++i)
        input[i] = rand() % (hi - lo - 1);
}

void init_input_values(int16_t *input, uint32_t length, int16_t lo, int16_t hi)
{
    for(uint32_t i = 0; i < length; i++)
        input[i] = rand() %(hi - lo -1);
}

int main()
{
    uint16_t *in_indices, *out_indices;
    int16_t *in_values, *kernel;
    int32_t *out_values, *out_values_ref;

    uint32_t* vtcm_mem;

    uint32_t fail = 0;
    uint32_t pass = 0;

    in_indices = (uint16_t*) memalign(128, sizeof(uint32_t) * IND_SZ * 2);
    in_values = (int16_t*) memalign(128, sizeof(int16_t) * IND_SZ);
    kernel = (int16_t*) memalign(128, sizeof(int16_t) * KERN_SZ * KERN_SZ);
    out_indices = (uint16_t*) memalign(128, sizeof(uint32_t) * IND_SZ * KERN_SZ * KERN_SZ* 2);
    out_values = (int32_t*) memalign(128, sizeof(int32_t) * IND_SZ * KERN_SZ * KERN_SZ);


    unsigned int context_id;
    if(compute_resource_attr_init)
    {
        compute_res_attr_t compute_res;
        unsigned char b_serialize = 1;

        HAP_compute_res_attr_init(&compute_res);
        HAP_compute_res_attr_set_serialize(&compute_res,b_serialize );
        HAP_compute_res_attr_set_vtcm_param(&compute_res,SCRATCHPAD_SZ , 1);

        unsigned int timeout_us = 10000;

        context_id = HAP_compute_res_acquire(&compute_res, timeout_us);
        if(context_id==0)
        {
            printf("Could not acquire VTCM");
        }
        vtcm_mem =(uint32_t*) HAP_compute_res_attr_get_vtcm_ptr(&compute_res);
    }

    printf("Test for qhdsp_sparse_conv function:\n");

    for(int i = 0; i < LOOPS; i++)
    {
        memset(vtcm_mem, 0, SCRATCHPAD_SZ);

        init_input_indices(in_indices, IND_SZ*2, 0, WIDTH-1);
        init_input_values(in_values, IND_SZ, -32768, 32767);
        init_input_values(kernel, KERN_SZ*KERN_SZ, -32768, 32767);

        qhdsp_sparse_conv_ref(in_indices, in_values, IND_SZ, kernel, KERN_SZ, WIDTH, HEIGHT, &out_values_ref);

        qhdsp_hvx_sparse_conv_ah(in_indices, IND_SZ, in_values, WIDTH, HEIGHT, kernel, KERN_SZ, out_values, vtcm_mem, SCRATCHPAD_SZ);

        for(uint32_t j = 0; j < IND_SZ; j++) {
            if(out_values[j] != out_values_ref[j])
            {
                printf("Error: qhdsp_hvx_sparse_conv_aw = %ld | OK = %ld \n",out_values[j], out_values_ref[j]);
                fail++;
            }
            else
            {
                pass++;
            }
        }
    }
    printf("%s ", (fail == 0) ? "PASSED" : "FAILED");
    printf("(%lu tests passed, %lu failed)\n", pass, fail);

    if(compute_resource_attr_init)
    {
        HAP_compute_res_release(context_id);
    }

    free(in_indices);
    free(in_values);
    free(kernel);
    free(out_indices);
    free(out_values);
    return 0;
}
#else
int main() { return 0; }
#endif // RUN_ON_HVX == 1
