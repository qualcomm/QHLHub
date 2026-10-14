/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_tan_af.c

@brief
    Benchmark for measuring performance of qhmath_hvx_tan_af and
    qhmath_tan_af functions.

    Benchmark measures number of cycles needed for executing
    qhmath_hvx_tan_af / qhmath_tan_af function certain number of times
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
    static range_float_t ranges0[] =
    {
        { -6.3f,     -1.0f },
        { -1.0f,      1.0f },
        {  1.0f,      6.3f }

    };
#else
    static range_float_t ranges0[] = {
        { -128000.0f,  -31.4f  },
        {    -31.4f,   -6.28f  },
        {     -6.28f,  -3.14f  },
        {     -3.14f,   0.0f   },
        {      0.0f,    3.14f  },
        {      3.14f,   6.28f  },
        {      6.28f,  31.4f   },
        {     31.4f, 128000.0f }
    };
#endif

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range_float_t))

#if RUN_ON_HVX == 1
    static float input[ARR_LEN];
#else
    static __attribute__((__aligned__(8))) float input[ARR_LEN];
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

    /* Initialize input from ranges0 */
    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        uint32_t idx0 = i % RANGE_CNT0;
        input[i] = ranges0[idx0].lo + (ranges0[idx0].hi - ranges0[idx0].lo) * ((float)rand() / (float)RAND_MAX);
    }

    #if RUN_ON_HVX == 1
        QHL_WP_RUN_UNARY_SINGLE_SIZE(qhmath_hvx_tan_af, input, ARR_LEN, float, float, NULL);
    #else
        QHL_WP_RUN_UNARY_SINGLE_SIZE(qhmath_tan_af, input, ARR_LEN, float, float, NULL);
    #endif

    return 0;
}
