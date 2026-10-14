/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_ah_vector_add_ab.c

@brief
    Benchmark for measuring performance of qhblas_hvx_ah_vector_add_ab function.

    Benchmark measures number of cycles needed for executing
    qhblas_hvx_ah_vector_add_ab function certain number of times
    on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"
#include "qhl_woker_pool_frame.h"
#include "qhmath.h"
#if (RUN_ON_HVX == 1)
    #include "qhblas_hvx.h"
#endif

#undef VEC_LEN
#define VEC_LEN 10
#undef VEC_MAX_ARR_LEN
#define VEC_MAX_ARR_LEN  1024

#if (RUN_ON_HVX == 1)
    static range_int8_t ranges0[] =
    {
        {  INT8_MIN, -50       },
        { -50,        50       },
        {  50,        INT8_MAX }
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
    static int8_t input_arr1[VEC_MAX_ARR_LEN];
    static int8_t input_arr2[VEC_MAX_ARR_LEN];
#endif

#define RANGE_CNT0   (sizeof(ranges0)/sizeof(*ranges0))
#define RANGE_VECTOR (sizeof(vector_ranges)/sizeof(*vector_ranges))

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
        for (uint32_t i = 0; i < VEC_LEN; ++i)
        {
            uint32_t range_index = i % RANGE_VECTOR;
            uint32_t lo = vector_ranges[range_index].lo;
            uint32_t hi = vector_ranges[range_index].hi;
            lengths_of_arrays[i] = lo + ((uint32_t)(((float)(hi - lo)) * (ABSF((float)rand() / (float)RAND_MAX))));
        }

        for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
        {
            uint32_t range_index = i % RANGE_CNT0;
            int8_t lo = ranges0[range_index].lo;
            int8_t hi = ranges0[range_index].hi;
            input_arr1[i] = lo + ((int8_t)(((float)(hi - lo)) * (((float)rand() / (float)RAND_MAX))));
        }

        for (uint32_t i = 0; i < VEC_MAX_ARR_LEN; ++i)
        {
            uint32_t range_index = i % RANGE_CNT0;
            int8_t lo = ranges0[range_index].lo;
            int8_t hi = ranges0[range_index].hi;
            input_arr2[i] = lo + ((int8_t)(((float)(hi - lo)) * (((float)rand() / (float)RAND_MAX))));
        }

        QHL_WP_RUN_BINARY_MULTI_SIZE(qhblas_hvx_ah_vector_add_ab, input_arr1, input_arr2, int8_t, int8_t, int16_t, NULL,
                                lengths_of_arrays, VEC_LEN);

    #endif
    return 0;
}
