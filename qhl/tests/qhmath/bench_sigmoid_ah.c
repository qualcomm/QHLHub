/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_sigmoid_ah.c

@brief
    Benchmark for measuring performance of qhmath_hvx_sigmoid_ah and
    qhmath_sigmoid_ah functions.

    Benchmark measures number of cycles needed for executing
    qhmath_hvx_sigmoid_ah / qhmath_sigmoid_ah function certain number of times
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
    #include "qhmath_hvx.h"
#else
    #include "qhmath.h"
#endif

#define ARR_LEN       1024

#if RUN_ON_HVX == 1
    static range_int16_t ranges0[] =
    {
        {  INT16_MIN, -100       },
        { -100,        100       },
        {  100,        INT16_MAX }
    };
#else
    static range_int16_t ranges0[] =
    {
        { -32768, 32767 }
    };
#endif

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(*ranges0))

#if RUN_ON_HVX == 1
    static int16_t input[ARR_LEN];
#else
    static __attribute__((__aligned__(8))) int16_t input[ARR_LEN];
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
        uint32_t idx = i % RANGE_CNT0;
        input[i] = (int16_t)(ranges0[idx].lo + (int16_t)(((float)(ranges0[idx].hi - ranges0[idx].lo)) * ((float)rand() / (float)RAND_MAX)));
    }

    #if RUN_ON_HVX == 1
        QHL_WP_RUN_UNARY_SINGLE_SIZE(qhmath_hvx_sigmoid_ah, input, ARR_LEN, int16_t, int16_t, NULL);
    #else
        QHL_WP_RUN_UNARY_SINGLE_SIZE(qhmath_sigmoid_ah, input, ARR_LEN, int16_t, int16_t, NULL);
    #endif

    return 0;
}
