/**=============================================================================
 * Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
 * SPDX-License-Identifier: BSD-3-Clause-Clear
 *
@file
    bench_polyphase_fir_decim_af.c

@brief
    Benchmark for measuring performance of qhdsp_hvx_polyphase_fir_decim_af
    function.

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

#define M_DECIM       4
#define P_BRANCHES    4
#define N_TAPS        16
#define INPUT_LEN     1024
#define OUTPUT_LEN    (INPUT_LEN / M_DECIM)
#define NR_ITERATIONS 10000

#if RUN_ON_HVX == 1
static float input[INPUT_LEN] __attribute__((aligned(128)));
static float coeffs[P_BRANCHES * N_TAPS] __attribute__((aligned(128)));
static float output[OUTPUT_LEN] __attribute__((aligned(128)));
#endif

int main(void)
{
#if RUN_ON_HVX != 1
    printf("No scalar kernel supported for qhl_polyphase_fir_decim_af\n");
    return 0;
#else
    for (uint32_t i = 0; i < INPUT_LEN; ++i)
    {
        input[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
    }
    for (uint32_t i = 0; i < P_BRANCHES * N_TAPS; ++i)
    {
        coeffs[i] = -1.0f + 2.0f * ((float)rand() / (float)RAND_MAX);
    }

    measurement_start();
    for (int i = 0; i < NR_ITERATIONS; ++i)
    {
        qhdsp_hvx_polyphase_fir_decim_af(input, output, coeffs, INPUT_LEN, M_DECIM, P_BRANCHES, N_TAPS);
    }
    measurement_finish();
    uint64_t total_cycles = measurement_get_cycles();
    double   total_us     = measurement_get_us();
    double cpc  = (double)total_cycles / (double)NR_ITERATIONS;
    double cpm  = cpc  / (double)OUTPUT_LEN;
    double uspc = total_us             / (double)NR_ITERATIONS;
    double uspm = uspc / (double)OUTPUT_LEN;
    printf("Benchmark: qhdsp_hvx_polyphase_fir_decim_af (input_len=%d, M=%d, P=%d, N=%d, iterations=%d)\n", INPUT_LEN, M_DECIM, P_BRANCHES, N_TAPS, NR_ITERATIONS);
    printf("  CPC  (cycles/call)    : %10.4f\n", cpc);
    printf("  CPM  (cycles/element) : %10.4f\n", cpm);
    printf("  USPC (us/call)        : %10.6f\n", uspc);
    printf("  USPM (us/element)     : %10.6f\n", uspm);

    return 0;
#endif
}
