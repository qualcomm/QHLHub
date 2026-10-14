/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_div_ahf.c

@brief
    Benchmark for measuring performance of qhmath_hvx_div_ahf function.

    Benchmark measures number of cycles needed for executing
    qhmath_hvx_div_ahf function certain number of times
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

#define VEC_LEN          10
#define VEC_MAX_ARR_LEN  1024

#if (RUN_ON_HVX == 1)
static range_float_t ranges0[] =
{
    { -100.0f, -1.0f   },
    { -1.0f,   -0.0f   },
    {  0.0f,    1.0f   },
    {  1.0f,    100.0f },
    { -50.0f,  -0.0f   },
    {  0.0f,    50.0f  },
    {  0.0f,    5.0f   },
    {  5.0f,    20.0f  }
};

static range_float_t ranges1[] =
{
    { -100.0f, -1.0f   },
    { -1.0f,   -0.0f   },
    {  0.0f,    1.0f   },
    {  1.0f,    100.0f },
    {  50.0f,   0.0f   },
    { -0.0f,   -50.0f  },
    {  5.0f,    20.0f  },
    {  0.0f,    5.0f   }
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
static __fp16 n_arr[VEC_MAX_ARR_LEN];
static __fp16 d_arr[VEC_MAX_ARR_LEN];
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

    /* Initialize lengths_of_arrays from vector_ranges */
    uint32_t range_vector = sizeof(vector_ranges)/sizeof(*vector_ranges);
    for (uint32_t i = 0; i < VEC_LEN; ++i)
    {
        uint32_t idx = i % range_vector;
        lengths_of_arrays[i] = vector_ranges[idx].lo + (uint32_t)((double)(vector_ranges[idx].hi - vector_ranges[idx].lo) * rand() / RAND_MAX);
    }

    /* Initialize n_arr from ranges0 */
    uint32_t range_cnt0 = sizeof(ranges0)/sizeof(*ranges0);
    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t idx = i % range_cnt0;
        n_arr[i] = (__fp16)(ranges0[idx].lo + (float)((double)(ranges0[idx].hi - ranges0[idx].lo) * rand() / RAND_MAX));
    }

    /* Initialize d_arr from ranges1 */
    uint32_t range_cnt1 = sizeof(ranges1)/sizeof(*ranges1);
    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t idx = i % range_cnt1;
        d_arr[i] = (__fp16)(ranges1[idx].lo + (float)((double)(ranges1[idx].hi - ranges1[idx].lo) * rand() / RAND_MAX));
    }

    QHL_WP_RUN_BINARY_MULTI_SIZE(qhmath_hvx_div_ahf, n_arr, d_arr,
                              __fp16, __fp16, __fp16, NULL,
                              lengths_of_arrays, VEC_LEN);

    #endif
    return 0;
}
