/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_div_aw.c

@brief
    Benchmark for measuring performance of qhmath_hvx_div_aw function.

    Benchmark measures number of cycles needed for executing
    qhmath_hvx_div_aw function certain number of times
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
static range_int32_t ranges0[] =
{
    { -999200000, -499600000 },
    { -499600000, -249800000 },
    { -249800000, 0          },
    { 0,          249800000  },
    { 249800000,  499600000  },
    { 499600000,  999200000  }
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
static int32_t input_arr1[VEC_MAX_ARR_LEN];
static int32_t input_arr2[VEC_MAX_ARR_LEN];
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

    /* Initialize input_arr1 from ranges0 */
    uint32_t range_cnt0 = sizeof(ranges0)/sizeof(*ranges0);
    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t idx = i % range_cnt0;
        input_arr1[i] = ranges0[idx].lo + (int32_t)((double)(ranges0[idx].hi - ranges0[idx].lo) * rand() / RAND_MAX);
    }

    /* Initialize input_arr2 from ranges0 */
    for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
    {
        uint32_t idx = i % range_cnt0;
        input_arr2[i] = ranges0[idx].lo + (int32_t)((double)(ranges0[idx].hi - ranges0[idx].lo) * rand() / RAND_MAX);
    }

    QHL_WP_RUN_BINARY_MULTI_SIZE(qhmath_hvx_div_aw, input_arr1, input_arr2, int32_t, int32_t, int32_t, NULL,
                              lengths_of_arrays, VEC_LEN);

    #endif
    return 0;
}
