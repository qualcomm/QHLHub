/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_f_vector_self_min_af.c

@brief
    Benchmark for measuring performance of qhblas_hvx_f_vector_self_min_af and
    qhblas_f_vector_self_min_af functions.

    Benchmark measures number of cycles needed for executing
    qhblas_hvx_f_vector_self_min_af / qhblas_f_vector_self_min_af function certain number of times
    on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include "qhl_common.h"

#if RUN_ON_HVX == 1
    #include "qhblas_hvx.h"
#else
    #include "qhblas.h"
#endif

#define ARR_LEN       1024
#define NR_ITERATIONS 10000

#if RUN_ON_HVX == 1
    static range_float_t ranges0[] =
    {
        { -1.0f,   -0.001f },
        { -0.001f, -0.0f   },
        {  0.0f,    0.001f },
        {  0.001f,  1.0f   }
    };
#else
    static range_float_t ranges0[] = {
        { -1.0f,     -0.001f },
        { -0.001f,   -0.0f   },
        {  0.0f,      0.001f },
        {  0.001f,    1.0f   }
    };
#endif

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range_float_t))

#if RUN_ON_HVX == 1
    #define float_a8_t __attribute__ ((__aligned__(8))) float      /**< 8-byte aligned float */
    static float input_arr[ARR_LEN];
#else
    static __attribute__((__aligned__(8))) float input_arr[ARR_LEN];
#endif

static float output;

static int32_t qhl_f_vector_self_min_af(float_a8_t *input, float *minimum, uint32_t size)
{
#if RUN_ON_HVX == 1
    return qhblas_hvx_f_vector_self_min_af((float *)input, minimum, size);
#else
    return qhblas_f_vector_self_min_af(input, minimum, size);
#endif
}

int main(void)
{
    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        uint32_t idx0 = i % RANGE_CNT0;
        input_arr[i] = ranges0[idx0].lo + (ranges0[idx0].hi - ranges0[idx0].lo) * ((float)rand() / (float)RAND_MAX);
    }

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhl_f_vector_self_min_af(input_arr, &output, ARR_LEN);
    }
    measurement_finish();
    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
#if RUN_ON_HVX == 1
    printf("Benchmark: qhblas_hvx_f_vector_self_min_af (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
#else
    printf("Benchmark: qhblas_f_vector_self_min_af (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
#endif
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
