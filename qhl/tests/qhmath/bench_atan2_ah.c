/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
   bench_atan2_ah.c

@brief   Benchmark for measuring performance of qhmath_atan2_ah function.

           Benchmark measures number of cycles needed for executing
           qhmath_atan2_ah function certain number of times on randomly generated values.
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
range_int16_t ranges[] =
{
    {-32768, 32767}
};

#define RANGE_CNT (sizeof(ranges) / sizeof(*ranges))

static __attribute__((__aligned__(8))) int16_t input_x[ARR_LEN];
static __attribute__((__aligned__(8))) int16_t input_y[ARR_LEN];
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

#if (RUN_ON_HVX == 1)
    printf("Not supported for vector\n");
    return 0;
#else
    for (int i = 0; i < ARR_LEN; ++i)
    {
        uint32_t ri = i % RANGE_CNT;
        int16_t lo = ranges[ri].lo;
        int16_t hi = ranges[ri].hi;
        input_x[i] = lo + (int16_t)((rand() % (hi - lo + 1)));
        input_y[i] = lo + (int16_t)((rand() % (hi - lo + 1)));
    }

    QHL_WP_RUN_BINARY_SINGLE_SIZE(qhmath_atan2_ah, input_x, input_y, ARR_LEN, int16_t, int16_t, int16_t, NULL);
#endif
    return 0;
}
