/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_vector_sub_ah.c

@brief
    Benchmark for measuring performance of qhblas_hvx_vector_sub_ah and
    qhblas_vector_sub_ah functions.

    Benchmark measures number of cycles needed for executing
    qhblas_hvx_vector_sub_ah / qhblas_vector_sub_ah function certain number of times
    on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "qhl_common.h"
#include "qhl_woker_pool_frame.h"

#if RUN_ON_HVX == 1
    #include "qhblas_hvx.h"
#else
    #include "qhblas.h"
#endif

#define ARR_LEN       1024

#if RUN_ON_HVX == 1
    static range_int16_t ranges0[] =
    {
        {  INT16_MIN, -1000      },
        { -1000,       1000      },
        {  1000,       INT16_MAX }
    };
#else
    static range_int16_t ranges0[] = {
        {  INT16_MIN, -1000      },
        { -1000,       1000      },
        {  1000,       INT16_MAX }
    };
#endif

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range_int16_t))

#if RUN_ON_HVX == 1
    static int16_t input_arr1[ARR_LEN];
    static int16_t input_arr2[ARR_LEN];
#else
    static __attribute__((__aligned__(8))) int16_t input_arr1[ARR_LEN];
    static __attribute__((__aligned__(8))) int16_t input_arr2[ARR_LEN];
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

    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        uint32_t idx0 = i % RANGE_CNT0;
        int16_t lo = ranges0[idx0].lo;
        int16_t hi = ranges0[idx0].hi;
        input_arr1[i] = lo + (int16_t)(((float)(hi - lo)) * ((float)rand() / (float)RAND_MAX));
        input_arr2[i] = lo + (int16_t)(((float)(hi - lo)) * ((float)rand() / (float)RAND_MAX));
    }

    #if RUN_ON_HVX == 1
        QHL_WP_RUN_BINARY_SINGLE_SIZE(qhblas_hvx_vector_sub_ah, input_arr1, input_arr2, ARR_LEN, int16_t, int16_t, int16_t, NULL);
    #else
        QHL_WP_RUN_BINARY_SINGLE_SIZE(qhblas_vector_sub_ah, input_arr1, input_arr2, ARR_LEN, int16_t, int16_t, int16_t, NULL);
    #endif

    return 0;
}
