/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_abs_af.c

@brief
    Benchmark for measuring performance of qhmath_abs_af function.

    Benchmark measures number of cycles needed for executing qhmath_abs_af function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#if (RUN_ON_HVX != 1)
	#include "qhmath.h"
#endif
#include "qhl_common.h"
#include "qhl_woker_pool_frame.h"

#define ARR_LEN       1024

#if (RUN_ON_HVX != 1)
typedef struct
{
    float lo;
    float hi;
} range;

range ranges[] = {
    {-1.0f, 1.0f},
    {-10000.0f, 10000.0f},
    {-1e+30f, 1e+30f}
};

#define RANGE_CNT (sizeof(ranges) / sizeof(range))

static __attribute__((__aligned__(8))) float a[ARR_LEN];
#endif

int main(int argc, char const *argv[])
{
    uint32_t requested_threads = 1;

    // Parse thread count from argv if provided
    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "threads=", 8) == 0) {
            requested_threads = atoi(argv[i] + 8);
            FARF(HIGH, "Prafull: Threads Requested is **** %d",requested_threads);
            break;
        }
    }
    
    qhl_wp_set_num_threads(requested_threads);

#if (RUN_ON_HVX == 1)
    printf("Not supported for vector\n");
    return 0;
#else
    for (int i = 0; i < ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT;
        float lo = ranges[range_index].lo;
        float hi = ranges[range_index].hi;
        a[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }

    QHL_WP_RUN_UNARY_SINGLE_SIZE(qhmath_abs_af, a, ARR_LEN, float, float, NULL);
#endif
    return 0;
}
