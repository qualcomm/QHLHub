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

#if RUN_ON_HVX == 1
    static range_float_t ranges0[] =
    {
        { -100.0f, -1.0f   },
        { -1.0f,   -0.0f   },
        {  0.0f,    1.0f   },
        {  1.0f,    100.0f },
        { -50.0f,  -0.0f   },
        {  0.0f,    50.0f  },
        {  0.0f,    5.0f   },
        {  5.0f,    20.0f  }
    };

    static range_float_t ranges1[] =
    {
        { -100.0f, -1.0f   },
        { -1.0f,   -0.0f   },
        {  0.0f,    1.0f   },
        {  1.0f,    100.0f },
        {  50.0f,   0.0f   },
        { -0.0f,   -50.0f  },
        {  5.0f,    20.0f  },
        {  0.0f,    5.0f   }
    };
#else
    static range_float_t ranges0[] = {
        { -1e+25f, 1e+25f },
        { -1e+25f, 1e+25f }
    };

    static range_float_t ranges1[] = {
        { -1e+25f, 1e+25f },
        { -1e+25f, 1e+25f }
    };
#endif

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range_float_t))
#define RANGE_CNT1 (sizeof(ranges1) / sizeof(range_float_t))

#if RUN_ON_HVX == 1
    static float input_num[ARR_LEN];
    static float input_den[ARR_LEN];
#else
    static __attribute__((__aligned__(8))) float input_num[ARR_LEN];
    static __attribute__((__aligned__(8))) float input_den[ARR_LEN];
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

    /* Initialize input_num from ranges0 and input_den from ranges1 */
    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        uint32_t idx0 = i % RANGE_CNT0;
        input_num[i] = ranges0[idx0].lo + (ranges0[idx0].hi - ranges0[idx0].lo) * ((float)rand() / (float)RAND_MAX);
        uint32_t idx1 = i % RANGE_CNT1;
        input_den[i] = ranges1[idx1].lo + (ranges1[idx1].hi - ranges1[idx1].lo) * ((float)rand() / (float)RAND_MAX);
    }

    #if RUN_ON_HVX == 1
        QHL_WP_RUN_BINARY_SINGLE_SIZE(qhmath_hvx_div_af, input_num, input_den, ARR_LEN, float, float, float, NULL);
    #else
        QHL_WP_RUN_BINARY_SINGLE_SIZE(qhmath_div_af, input_num, input_den, ARR_LEN, float, float, float, NULL);
    #endif

    return 0;
}
