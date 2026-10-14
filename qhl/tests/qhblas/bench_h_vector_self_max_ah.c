/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_h_vector_self_max_ah.c

@brief
    Benchmark for measuring performance of qhblas_hvx_h_vector_self_max_ah and
    qhblas_h_vector_self_max_ah functions.

    Benchmark measures number of cycles needed for executing
    qhblas_hvx_h_vector_self_max_ah / qhblas_h_vector_self_max_ah function certain number of times
    on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include "qhl_common.h"

#if RUN_ON_HVX == 1
    #include "qhblas_hvx.h"
#else
    #include "qhblas.h"
#endif

#define ARR_LEN       1024
#define NR_ITERATIONS 10000

#if RUN_ON_HVX == 1
    static range_int16_t ranges0[] =
    {
        {  INT16_MIN, -1000      },
        { -1000,       1000      },
        {  1000,       INT16_MAX }
    };
#else
    static range_int16_t ranges0[] = {
        {  INT16_MIN, -1000      },
        { -1000,       1000      },
        {  1000,       INT16_MAX }
    };
#endif

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range_int16_t))

#if RUN_ON_HVX == 1
    #define int16_a8_t __attribute__ ((__aligned__(8))) int16_t     /**< 8-byte aligned int16_t */
    static int16_t input_arr[ARR_LEN];
#else
    static __attribute__((__aligned__(8))) int16_t input_arr[ARR_LEN];
#endif

static int16_t output;

static int32_t qhl_h_vector_self_max_ah(int16_a8_t *input, int16_t *maximum, uint32_t size)
{
#if RUN_ON_HVX == 1
    return qhblas_hvx_h_vector_self_max_ah((int16_t *)input, maximum, size);
#else
    return qhblas_h_vector_self_max_ah(input, maximum, size);
#endif
}

int main(void)
{
    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        uint32_t idx0 = i % RANGE_CNT0;
        int16_t lo = ranges0[idx0].lo;
        int16_t hi = ranges0[idx0].hi;
        input_arr[i] = lo + (int16_t)(((float)(hi - lo)) * ((float)rand() / (float)RAND_MAX));
    }

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhl_h_vector_self_max_ah(input_arr, &output, ARR_LEN);
    }
    measurement_finish();
    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
#if RUN_ON_HVX == 1
    printf("Benchmark: qhblas_hvx_h_vector_self_max_ah (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
#else
    printf("Benchmark: qhblas_h_vector_self_max_ah (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
#endif
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
