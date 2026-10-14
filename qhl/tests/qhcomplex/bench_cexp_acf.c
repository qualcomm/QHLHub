/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_cexp_acf.c

@brief
    Benchmark for measuring performance of qhcomplex_hvx_cexp_acf (vector) and
    qhcomplex_cexp_acf (scalar) function.

    Benchmark measures number of cycles needed for executing the function
    certain number of times on randomly generated values.
    Performance is shown in cycles per call (CPC) and it is calculated as

    CPC = elapsed_nr_of_cycles / nr_of_calls

=============================================================================**/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#include "qhl_common.h"
#if RUN_ON_HVX == 1
    #include "qhcomplex_hvx.h"
#else
    #include "qhcomplex.h"
#endif

#define ARR_LEN       1024
#define NR_ITERATIONS 10000

static range_float_t ranges0[] = {
    { -1.0f, -0.001f },
    { -0.001f, 0.0f   },
    {  0.0f,   0.001f },
    {  0.001f, 1.0f   }
};

#define RANGE_CNT0 (sizeof(ranges0) / sizeof(range_float_t))

#if RUN_ON_HVX == 1
static float complex input[ARR_LEN] __attribute__((aligned(128)));
static float complex output[ARR_LEN] __attribute__((aligned(128)));
#else
static float complex input[ARR_LEN];
static float complex output[ARR_LEN];
#endif

static int32_t qhl_cexp_acf(float complex *input, float complex *output, uint32_t size)
{
#if RUN_ON_HVX == 1
    return qhcomplex_hvx_cexp_acf(input, output, size);
#else
    return qhcomplex_cexp_acf(input, output, size);
#endif
}

int main(void)
{
    for (uint32_t i = 0; i < ARR_LEN; ++i)
    {
        uint32_t idx0 = i % RANGE_CNT0;
        float real = ranges0[idx0].lo + (ranges0[idx0].hi - ranges0[idx0].lo) * ((float)rand() / (float)RAND_MAX);
        float imag = ranges0[idx0].lo + (ranges0[idx0].hi - ranges0[idx0].lo) * ((float)rand() / (float)RAND_MAX);
        input[i] = _F_COMPLEX_(real, imag);
    }

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhl_cexp_acf(input, output, ARR_LEN);
    }
    measurement_finish();
    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)ARR_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)ARR_LEN;
#if RUN_ON_HVX == 1
    printf("Benchmark: qhcomplex_hvx_cexp_acf (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
#else
    printf("Benchmark: qhcomplex_cexp_acf (arr_len=%d, iterations=%d)\n", ARR_LEN, NR_ITERATIONS);
#endif
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
}
