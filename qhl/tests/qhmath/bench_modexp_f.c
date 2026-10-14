/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_modexp_f.c

@brief
    Benchmark for measuring performance of qhmath_modexp_f function.

    Benchmark measures number of cycles needed for executing qhmath_modexp_f function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "qhl_common.h"
#include "qhl_woker_pool_frame.h"
#if (RUN_ON_HVX != 1)
	#include "qhmath.h"
#endif

#define ARR_LEN 1024

#if (RUN_ON_HVX != 1)
//typedef struct { float lo; float hi; } range_float_t;

range_float_t ranges_a0[] = {
  {-1000.0f, -1.0f},
  {-1.0f, 0.0f},
  {0.0f, 1.0f},
  {1.0f, 1000.0f}
};

#define RANGE_CNT (sizeof(ranges_a0) / sizeof(*ranges_a0))

static float a0[ARR_LEN];
const int32_t new_exponent = 5;

typedef struct
{
    int32_t k;
} modexp_f_params_t;

static intptr_t qhl_modexp_f(void *input, void *output, size_t size, void *params)
{
    float *in = (float*)input;
    float *out = (float*)output;
    modexp_f_params_t *p = (modexp_f_params_t*)params;
    for (size_t i = 0; i < size; ++i)
    {
        out[i] = qhmath_modexp_f(in[i], p->k);
    }
    return 0;
}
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
        for (uint32_t i = 0; i < ARR_LEN; ++i)
        {
            uint32_t idx = i % RANGE_CNT;
            a0[i] = ranges_a0[idx].lo + (ranges_a0[idx].hi - ranges_a0[idx].lo) * ((float)rand() / (float)RAND_MAX);
        }

        modexp_f_params_t params = { new_exponent };

        QHL_WP_RUN_UNARY_SINGLE_SIZE(qhl_modexp_f, a0, ARR_LEN, float, float, &params);
    #endif

    return 0;
}
