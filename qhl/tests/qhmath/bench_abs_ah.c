
/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
   bench_abs_ah.c

@brief
   Benchmark for qhmath_abs_ah: absolute value on int16 array.

   Reports per-call and per-element metrics:
     CPC  - cycles per call
     CPM  - cycles per element  (CPC / ARR_LEN)
     USPC - microseconds per call
     USPM - microseconds per element  (USPC / ARR_LEN)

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
/* 8-byte-aligned int16 buffer */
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

#if (RUN_ON_HVX == 1)
    printf("Not supported for vector\n");
    return 0;
#else
    /* Input initialisation: uniform random values in [-32768, 32767] */
    for (int i = 0; i < ARR_LEN; ++i)
    {
        int16_t lo = -32768;
        int16_t hi =  32767;
        input[i] = lo + (int16_t)(((float)(hi - lo)) * ((float)rand() / (float)RAND_MAX));
    }

    QHL_WP_RUN_UNARY_SINGLE_SIZE(qhmath_abs_ah, input, ARR_LEN, int16_t, int16_t, NULL);
#endif
    return 0;
}
