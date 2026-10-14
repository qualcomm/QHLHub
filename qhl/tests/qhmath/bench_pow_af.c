/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_pow_af.c

@brief
    Benchmark for measuring performance of qhmath_hvx_pow_af function.

    Benchmark measures number of cycles needed for executing
    qhmath_hvx_div_asf function certain number of times
    on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#include "qhl_woker_pool_frame.h"
#include "qhblas_test.h"

#if (RUN_ON_HVX == 1)
    #include "qhmath_hvx.h"
#endif

#define VEC_LEN           10
#define VEC_MAX_ARR_LEN  1024

#if (RUN_ON_HVX == 1)
static range_float_t ranges0[] =
{
    { -5.0f, -1.0f },
    { -5.0f, -1.0f },
    { -1.0f, -0.0f },
    {  0.0f,  1.0f },
    {  1.0f,  5.0f },
    { -5.0f, -0.0f },
    {  0.0f,  5.0f },
    {  0.0f,  2.0f },
    {  2.0f,  5.0f }
};

static range_float_t ranges1[] =
{
    {  3.0f,  3.0f },
    { -5.0f, -1.0f },
    { -1.0f, -0.0f },
    {  0.0f,  1.0f },
    {  1.0f,  5.0f },
    {  0.0f,  5.0f },
    { -5.0f, -0.0f },
    {  2.0f,  5.0f },
    {  0.0f,  2.0f }
};


static range_uint32_t vector_ranges[] =
{
    { 0,     10     },
    { 10,    100    },
    { 100,   1000   },
    { 1000,  10000  },
    { 10000, 100000 }
};

static uint32_t lengths_of_arrays[VEC_LEN];
static float input_x[VEC_MAX_ARR_LEN];
static float input_y[VEC_MAX_ARR_LEN];
#endif

int main(int argc, char const *argv[])
{
    uint32_t requested_threads = 1;

    // Parse thread count from argv if provided
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "threads=", 8) == 0) {
            requested_threads = atoi(argv[i] + 8);
            FARF(HIGH, "Threads Requested is %d",requested_threads);
            break;
        }
    }
    
    qhl_wp_set_num_threads(requested_threads);

    #if(RUN_ON_HVX != 1)
        printf("Not supported for scalar\n");
        return 0;
    #else

    uint32_t RANGE_CNT0   = sizeof(ranges0) / sizeof(*ranges0);
    uint32_t RANGE_CNT1   = sizeof(ranges1) / sizeof(*ranges1);
    uint32_t RANGE_VECTOR = sizeof(vector_ranges) / sizeof(*vector_ranges);

    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_VECTOR;
        lengths_of_arrays[i] = vector_ranges[range_index].lo
            + (uint32_t)(((float)(vector_ranges[range_index].hi - vector_ranges[range_index].lo))
                         * ((float)rand() / (float)RAND_MAX));
    }

    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT0;
        input_x[i] = ranges0[range_index].lo
            + (float)(ranges0[range_index].hi - ranges0[range_index].lo)
              * ((float)rand() / (float)RAND_MAX);
    }

    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT1;
        input_y[i] = ranges1[range_index].lo
            + (float)(ranges1[range_index].hi - ranges1[range_index].lo)
              * ((float)rand() / (float)RAND_MAX);
    }

    QHL_WP_RUN_BINARY_MULTI_SIZE(qhmath_hvx_pow_af, input_x, input_y, float, float, float, NULL,
                              lengths_of_arrays, VEC_LEN);

    #endif
    return 0;
}
