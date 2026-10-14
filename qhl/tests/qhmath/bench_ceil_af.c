/* 
 Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 SPDX-License-Identifier: BSD-3-Clause-Clear
*/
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

#define MAX_FLT __FLT_MAX__

#if RUN_ON_HVX == 1
    static range_float_t ranges0[] =
    {
        { -1000.0f, -100.0f  },
        { -100.0f,   100.0f  },
        {  100.0f,   1000.0f }
    };
#else
    static range_float_t ranges0[] = {
        { -MAX_FLT,    -4194304.0f },
        { -4194304.0f, -1024.0f    },
        { -1024.0f,    -1.0f       },
        { -1.0f,       -0.25f      },
        {  0.25f,       1.0f       },
        {  1.0f,        1024.0f    },
        {  1024.0f,     4194304.0f },
        {  4194304.0f,  MAX_FLT    }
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
    for (int i = 0; i < ARR_LEN; ++i)
    {
        uint32_t range_index = i % RANGE_CNT0;
        float lo = ranges0[range_index].lo;
        float hi = ranges0[range_index].hi;
        input[i] = lo + (hi - lo) * ((float)rand() / (float)RAND_MAX);
    }

    #if RUN_ON_HVX == 1
        QHL_WP_RUN_UNARY_SINGLE_SIZE(qhmath_hvx_ceil_af, input, ARR_LEN, float, float, NULL);
    #else
        QHL_WP_RUN_UNARY_SINGLE_SIZE(qhmath_ceil_af, input, ARR_LEN, float, float, NULL);
    #endif
}
