/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_atan2_af.c

@brief
    Benchmark for measuring performance of qhmath_atan2_af function.

    Benchmark measures number of cycles needed for executing qhmath_atan2_af function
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
} range0;

typedef struct
{
    float lo;
    float hi;
} range1;

range0 ranges0[] = {
    {-10000.0f, 0.0f},
    {-1.0f, 1.0f},
    {0.0f, 10000.0f}
};
range1 ranges1[] = {
    {1.71f, 3.14f},
    {-1.71f, 1.71f},
    {-1.71f, -3.14f}
};

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range0))
#define RANGE_CNT1 (sizeof(ranges1) / sizeof(range1))

static __attribute__((__aligned__(8))) float a0[ARR_LEN];
static __attribute__((__aligned__(8))) float a1[ARR_LEN];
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
        uint32_t ri0 = i % RANGE_CNT0;
        float lo0 = ranges0[ri0].lo;
        float hi0 = ranges0[ri0].hi;
        a0[i] = lo0 + (hi0 - lo0) * ((float)rand() / (float)RAND_MAX);

        uint32_t ri1 = i % RANGE_CNT1;
        float lo1 = ranges1[ri1].lo;
        float hi1 = ranges1[ri1].hi;
        a1[i] = lo1 + (hi1 - lo1) * ((float)rand() / (float)RAND_MAX);
    }

    QHL_WP_RUN_BINARY_SINGLE_SIZE(qhmath_atan2_af, a0, a1, ARR_LEN, float, float, float, NULL);
#endif
    return 0;
}
