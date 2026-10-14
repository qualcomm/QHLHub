/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_iir_biquad_af.c

@brief
    Benchmark for measuring performance of qhdsp_hvx_iir_biquad_af function.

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
    #include "qhdsp_hvx.h"
#endif

#define N             1024
#define NR_ITERATIONS 10000

#if RUN_ON_HVX == 1
static float input[N] __attribute__((aligned(128)));
static float output[N] __attribute__((aligned(128)));
#endif

int main(void)
{
#if RUN_ON_HVX != 1
    printf("No scalar kernel supported for qhl_iir_biquad_af\n");
    return 0;
#else
    for (uint32_t i = 0; i < N; ++i)
    {
        input[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
    }

    float b0 = 0.0201f, b1 = 0.0402f, b2 = 0.0201f;
    float a1 = -1.5610f, a2 = 0.6414f;
    float state[4] = {0.0f, 0.0f, 0.0f, 0.0f};

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhdsp_hvx_iir_biquad_af(input, output, N, b0, b1, b2, a1, a2, state);
    }
    measurement_finish();
    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)N;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)N;
    printf("Benchmark: qhdsp_hvx_iir_biquad_af (n=%d, iterations=%d)\n", N, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
#endif
}
